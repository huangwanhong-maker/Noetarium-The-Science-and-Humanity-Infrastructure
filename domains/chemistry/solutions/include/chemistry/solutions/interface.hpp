// Planar Poisson-Boltzmann electrostatics with a compact Stern layer and
// independent protonation sites. Potentials are relative to bulk liquid.
#pragma once
#include <chemistry/solutions/titration.hpp>
#include <calx/quadrature/gauss_kronrod.hpp>
#include <physis/units/constants.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

namespace chemistry::solutions::surface {
namespace si = physis::units::si;
inline constexpr double faraday = si::elementary_charge * si::avogadro; // C/mol
inline constexpr double gas_constant = si::boltzmann * si::avogadro;
inline constexpr double vacuum_permittivity = 8.8541878188e-12; // F/m, CODATA 2022

struct Medium {
  double temperature = 298.15;         // K
  double relative_permittivity = 78.37;
  double solvent_density = 997.;       // kg of solvent per m^3 of solution
};

struct Site {
  double density;          // mol of sites per m^2
  int charge;              // fully protonated form
  std::vector<double> pka; // intrinsic successive pKa, no electrostatic correction
};

struct Surface {
  std::vector<Site> sites;
  double fixed_charge = 0; // C/m^2
  double stern_capacitance = std::numeric_limits<double>::infinity(); // F/m^2
};

struct SiteState {
  double charge = 0;      // C/m^2
  double capacitance = 0; // -d(site charge)/dV at fixed bulk pH, F/m^2
  std::vector<std::vector<double>> fractions;
};

struct Diffuse {
  double charge, capacitance; // supported wall charge C/m^2, d(charge)/dVd in F/m^2
};

struct Interface {
  double potential, diffuse_potential; // V at reaction and diffuse planes
  double ph;                           // at reaction plane
  SiteState sites;
  Diffuse diffuse;
  double electronic_charge;          // C/m^2
  double charge_residual;            // supported minus fixed, site and electronic charge
  double electrostatic_capacitance;  // Stern and diffuse in series, F/m^2
  double differential_capacitance;   // d(electronic charge)/dV at equilibrium, F/m^2
  double dpotential_dph;             // at fixed electronic charge and screening composition
};

struct ProfilePoint {
  double potential, field, charge_density; // V, outward V/m, C/m^3
  std::vector<double> concentrations;     // mol/m^3, in bulk input order
};

namespace detail {
inline void validate_surface(const Surface& wall) {
  if (!(wall.stern_capacitance > 0 && std::isfinite(wall.fixed_charge)))
    throw std::invalid_argument("invalid compact layer");
  for (const auto& site : wall.sites) {
    if (!(site.density > 0 && std::isfinite(site.density) && std::abs(double(site.charge)) <= 20)
        || site.pka.empty() || site.pka.size() > 20)
      throw std::invalid_argument("invalid surface site");
    for (double k : site.pka)
      if (!(std::abs(k) <= 100)) throw std::invalid_argument("invalid intrinsic pKa");
  }
}

inline SiteState binding(const Surface& wall, double ph, double vt) {
  if (!std::isfinite(ph)) throw std::overflow_error("nonfinite local pH");
  SiteState result;
  for (const auto& site : wall.sites) {
    auto& f = result.fractions.emplace_back(1,0.);
    for (double k : site.pka) f.push_back(f.back()+ph-k);
    const double peak = *std::max_element(f.begin(),f.end());
    double total = 0;
    for (auto& a : f) {
      a = std::pow(10.,a-peak);
      total += a;
    }
    double mean = 0, variance = 0;
    for (std::size_t j = 0; j < f.size(); ++j) {
      f[j] /= total;
      mean += f[j]*(site.charge-static_cast<int>(j));
      for (std::size_t i = 0; i < j; ++i) variance += f[j]*f[i]*(j-i)*(j-i);
    }
    result.charge += faraday*site.density*mean;
    result.capacitance += faraday*site.density*variance/vt;
  }
  if (!std::isfinite(result.charge) || !std::isfinite(result.capacitance))
    throw std::overflow_error("surface charge overflow");
  return result;
}

inline double exprel(double x) { return x == 0 ? 1. : std::expm1(x)/x; }

// 2 (exp(x)-1-x)/x^2, including the removable singularity.
inline double second(double x) {
  if (std::abs(x) < .01)
    return 1+x*(1./3+x*(1./12+x*(1./60+x*(1./360+x*(1./2520+x/20160)))));
  return 2*(std::expm1(x)-x)/(x*x);
}

template<class F> double integral(F&& f, double a, double b) {
  if (a == b) return 0;
  auto result = calx::quadrature::integrate(f,a,b,1e-14,2e-13,256);
  if (!result.converged || !std::isfinite(result.value))
    throw std::runtime_error("unresolved double-layer integral");
  return result.value;
}

inline std::vector<Ion> assemble(const Mixture& mix, const BufferResponse& r) {
  const auto& s = r.solution;
  std::vector<Ion> ions{{s.hydrogen,1},{s.hydroxide,-1}};
  ions.insert(ions.end(),mix.spectators.begin(),mix.spectators.end());
  for (std::size_t i = 0; i < mix.acids.size(); ++i) {
    int z = mix.acids[i].charge;
    for (double m : s.populations[i]) ions.push_back({m,z--});
  }
  if (r.carbonate) {
    int z = 0;
    for (double m : *r.carbonate) ions.push_back({m,z--});
  }
  return ions;
}
} // namespace detail

class Electrolyte {
 public:
  // Ion::amount is mol/kg solvent. The supplied mobile species must be neutral
  // in aggregate. Include every screening ion, including mobile proton forms.
  Electrolyte(double ph, std::vector<Ion> ions, Medium medium = {})
      : ph_(ph), ions_(std::move(ions)), medium_(medium), epsilon_(medium.relative_permittivity*vacuum_permittivity),
        vt_(gas_constant*medium.temperature/faraday) {
    if (!(std::isfinite(ph) && vt_ > 0 && epsilon_ > 0 && medium.solvent_density > 0 &&
          std::isfinite(vt_+epsilon_+medium.solvent_density)))
      throw std::invalid_argument("invalid bulk medium");
    long double sum = 0, absolute = 0, moment = 0;
    for (auto [m,z] : ions_) {
      if (!(m >= 0 && std::isfinite(m) && std::abs(double(z)) <= 40))
        throw std::invalid_argument("invalid mobile ion");
      if (!m || !z) continue;
      max_valence_ = std::max(max_valence_,std::abs(z));
      const long double q = static_cast<long double>(m)*z;
      sum += q;
      absolute += std::abs(q);
      moment += q*z;
    }
    if (!(absolute > 0 && std::abs(sum) <= 1e-10L*absolute && moment <= std::numeric_limits<double>::max()))
      throw std::invalid_argument("expected electroneutral bulk mobile ions");
    moment_ = static_cast<double>(moment);
    inverse_length_ = std::sqrt(faraday*medium.solvent_density*moment_/(epsilon_*vt_));
    if (!(inverse_length_ > 0 && std::isfinite(inverse_length_) && epsilon_*inverse_length_ > 0 &&
          std::isfinite(epsilon_*inverse_length_)))
      throw std::overflow_error("invalid screening scale");
  }

  static Electrolyte from_solution(const Mixture& mix, Conditions c = {}, Medium medium = {}) {
    const auto r = buffer_response(mix,c);
    return {r.solution.ph,detail::assemble(mix,r),medium};
  }

  static Electrolyte from_titration(Mixture initial, Titrant stock, double dose,
                                     Conditions c = {}, Medium medium = {}) {
    const auto p = titrate(initial,stock,dose,c);
    const double dilution = 1/(1+dose);
    for (auto& ion : initial.spectators) ion.amount *= dilution;
    initial.spectators.push_back({stock.molality*(dose*dilution),static_cast<int>(stock.reagent)});
    return {p.buffer.solution.ph,detail::assemble(initial,p.buffer),medium};
  }

  double ph() const { return ph_; }
  const std::vector<Ion>& ions() const { return ions_; }
  const Medium& medium() const { return medium_; }
  double permittivity() const { return epsilon_; }
  double thermal_voltage() const { return vt_; }
  double debye_length() const { return 1/inverse_length_; } // m
  double ionic_strength() const { return moment_/2; }       // mol/kg

  // Generalized Grahame relation. Positive supported charge means a
  // negatively charged diffuse layer.
  Diffuse diffuse(double potential) const {
    const auto scale = reduced(potential/vt_);
    const double c0 = epsilon_*inverse_length_;
    const Diffuse result{c0*potential*scale.field, c0*scale.derivative};
    if (!(std::isfinite(result.charge) && result.capacitance > 0 && std::isfinite(result.capacitance)))
      throw std::overflow_error("diffuse layer overflow");
    return result;
  }

  Interface at_charge(const Surface& wall, double electronic = 0) const {
    return solve(wall,electronic,false);
  }

  Interface at_potential(const Surface& wall, double voltage) const {
    return solve(wall,voltage,true);
  }

  // Distance measured outward from the start of the diffuse layer.
  ProfilePoint profile(double diffuse_potential, double distance) const {
    const double start = diffuse_potential/vt_;
    reduced(start);
    if (!(distance >= 0 && std::isfinite(distance))) throw std::invalid_argument("invalid diffuse distance");
    const double y = potential_at(start,distance*inverse_length_);
    const auto scale = reduced(y);
    const double voltage = y*vt_, field = inverse_length_*voltage*scale.field;
    const double charge = -faraday*medium_.solvent_density*moment_*y*scale.field*scale.derivative;
    if (!std::isfinite(field) || !std::isfinite(charge)) throw std::overflow_error("profile overflow");
    ProfilePoint p{voltage,field,charge,{}};
    for (auto [m,z] : ions_) {
      const double value = m ? medium_.solvent_density*m*std::exp(-z*y) : 0.;
      if (!std::isfinite(value)) throw std::overflow_error("local concentration overflow");
      p.concentrations.push_back(value);
    }
    return p;
  }

  // Integrated diffuse excess over bulk, mol/m^2. Bound ions are excluded.
  std::vector<double> excess(double diffuse_potential) const {
    const double end = diffuse_potential/vt_;
    reduced(end);
    std::vector<double> values;
    for (auto [m,z] : ions_) {
      double excess = 0;
      if (m && z) {
        const double integral = detail::integral([&](double y) {
          return -z*detail::exprel(-z*y)/reduced(y).field;
        },0,end);
        excess = medium_.solvent_density*m*integral/inverse_length_;
      }
      if (!std::isfinite(excess)) throw std::overflow_error("surface excess overflow");
      values.push_back(excess);
    }
    return values;
  }

  // Lippmann integral at fixed reservoir chemical potentials, J/m^2.
  double tension_change(const Surface& wall, double initial, double final) const {
    detail::validate_surface(wall);
    if (!std::isfinite(initial) || !std::isfinite(final)) throw std::invalid_argument("invalid potential range");
    return -detail::integral([&](double v) { return at_potential(wall,v).electronic_charge; },initial,final);
  }

 private:
  double ph_;
  std::vector<Ion> ions_;
  Medium medium_;
  double epsilon_, vt_, moment_, inverse_length_;
  int max_valence_ = 0;

  // -dy/d(kappa*x) = y * field. The linear bulk terms cancel by
  // electroneutrality. Both sums have nonnegative terms even near y=0.
  struct Reduced { double field, derivative; };
  Reduced reduced(double y) const {
    if (!(std::abs(y)*max_valence_ <= 700))
      throw std::range_error("unresolved Boltzmann factor");
    if (y == 0) return {1,1};
    double sum = 0, slope = 0;
    for (auto [m,z] : ions_) if (m && z) {
      const double weight = m*z*z/moment_, x = -z*y;
      sum += weight*detail::second(x);
      slope += weight*detail::exprel(x);
    }
    const double field = std::sqrt(sum);
    if (!(field > 0 && slope > 0 && std::isfinite(field+slope)))
      throw std::overflow_error("invalid Poisson-Boltzmann integral");
    return {field,slope/field};
  }

  double potential_at(double y, double distance) const {
    if (y == 0 || distance == 0) return y;
    // u = log(|y(0)/y(x)|) removes the far-field singularity. Once
    // |z*y| < exp(-34), the remaining integral is linear to roundoff.
    const double limit = 34+std::log(std::max(1.,max_valence_*std::abs(y)));
    auto length = [&](double u) {
      return detail::integral([&](double s) { return 1/reduced(y*std::exp(-s)).field; },0,u);
    };
    double lo = 0, hi = limit, u = std::min(distance,limit);
    for (int i = 0; i < 80; ++i) {
      const double value = length(u), local = y*std::exp(-u);
      if (u == limit && value <= distance) return local*std::exp(-(distance-value));
      if (std::abs(value-distance) <= 2e-13*std::max(1.,distance)) return local;
      if (value < distance) lo = u;
      else hi = u;
      const double trial = u-(value-distance)*reduced(local).field;
      if (trial >= limit && hi == limit && value < distance) u = limit;
      else u = trial > lo && trial < hi ? trial : std::midpoint(lo,hi);
    }
    throw std::runtime_error("unresolved diffuse profile");
  }

  Interface solve(const Surface& wall, double prescribed, bool potentiostatic) const {
    detail::validate_surface(wall);
    if (!std::isfinite(prescribed)) throw std::invalid_argument("invalid surface boundary");
    auto residual = [&](double y) {
      const auto layer = diffuse(y*vt_);
      const double v = y*vt_+layer.charge/wall.stern_capacitance;
      if (potentiostatic) return v-prescribed;
      const auto sites = detail::binding(wall,ph_+v/(vt_*std::numbers::ln10),vt_);
      return layer.charge-wall.fixed_charge-sites.charge-prescribed;
    };
    // The supported charge increases with diffuse potential and binding
    // charge decreases with reaction potential. The residual is monotone.
    const double r0 = residual(0);
    double y = 0;
    if (r0 != 0) {
      const double direction = r0 < 0 ? 1. : -1.;
      const double limit = 699./max_valence_;
      double lo = 0, hi = 1;
      while (direction*residual(direction*hi) < 0) {
        if (hi == limit) throw std::range_error("surface solution outside Boltzmann range");
        hi = std::min(2*hi,limit);
      }
      for (int i = 0; i < 1100; ++i) {
        const double mid = std::midpoint(lo,hi);
        if (mid == lo || mid == hi) break;
        const double test = direction*residual(direction*mid);
        if (test == 0) { lo = hi = mid; break; }
        if (test < 0) lo = mid;
        else hi = mid;
      }
      y = direction*std::midpoint(lo,hi);
    }
    const auto layer = diffuse(y*vt_);
    const double voltage = y*vt_+layer.charge/wall.stern_capacitance;
    const double local_ph = ph_+voltage/(vt_*std::numbers::ln10);
    auto sites = detail::binding(wall,local_ph,vt_);
    const double required = layer.charge-wall.fixed_charge-sites.charge;
    const double electronic = potentiostatic ? required : prescribed;
    const double electrostatic = 1/(1/layer.capacitance+1/wall.stern_capacitance);
    const double differential = electrostatic+sites.capacitance;
    const double sensitivity = -vt_*std::numbers::ln10*(sites.capacitance/differential);
    double scale = std::abs(layer.charge)+std::abs(wall.fixed_charge)+std::abs(sites.charge)+std::abs(electronic);
    for (const auto& site : wall.sites) scale += faraday*site.density;
    if (!(std::isfinite(scale) && electrostatic > 0 && std::isfinite(differential) && std::isfinite(sensitivity) &&
          std::abs(required-electronic) <= 1e-11*std::max(scale,1e-8) &&
          (!potentiostatic || std::abs(voltage-prescribed) <= 1e-12*std::max(vt_,std::abs(prescribed)))))
      throw std::range_error("unresolved surface equilibrium");
    return {voltage,y*vt_,local_ph,std::move(sites),layer,electronic,required-electronic,
            electrostatic,differential,sensitivity};
  }
};
} // namespace chemistry::solutions::surface
