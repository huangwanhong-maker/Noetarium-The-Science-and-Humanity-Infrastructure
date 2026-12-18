// One-dimensional isothermal Poisson-Nernst-Planck transport.
// SI units. Index order for concentrations and fluxes is [species][space].
#pragma once
#include <chemistry/solutions/interface.hpp>
#include <calx/linalg/band.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace chemistry::solutions::transport {
using Vector = std::vector<double>;
using Profiles = std::vector<Vector>;
using surface::faraday;
using surface::gas_constant;

struct Species {
  int charge;
  double diffusion; // m^2/s
};

struct Port {
  double potential = 0;    // V at the end of a step
  Vector concentrations{}; // mol/m^3. Empty means zero flux of all species.
  bool blocking() const { return concentrations.empty(); }
};

struct Options {
  double tolerance = 1e-11;       // absolute log concentration and reduced voltage correction
  std::size_t max_iterations = 60;
};

struct State {
  double time = 0;
  Vector potential;              // V at grid nodes
  Profiles concentrations;       // mol/m^3 at grid nodes
  Vector displacement;           // D along x, C/m^2 at faces including both ports
  Vector inventory;              // mol/m^2
  std::array<double,2> charge{};  // external plate charges in C/m^2
  double charge_residual = 0;     // C/m^2
  double free_energy = 0;         // J/m^2, electrode potential ensemble
};

struct EnergyBalance {
  double external_work;   // J/m^2, reservoir input and potential-control work
  double free_energy_change, dissipated, numerical_loss;
  double residual;
};

struct Report {
  std::size_t iterations = 0;
  double correction = 0;
  Profiles flux; // mol/(m^2 s), positive from left to right at all faces
  Vector ionic_current, displacement_current, total_current; // A/m^2
  Vector material_residual; // inventory rate minus net influx, mol/(m^2 s)
  double current = 0;       // total current at left port
  double current_defect = 0; // largest deviation from current
  double dissipation = 0, reservoir_power = 0; // W/m^2
  std::optional<EnergyBalance> energy; // time steps only
};

namespace detail {
inline void validate_species(Species s) {
  if (!(s.diffusion > 0 && std::isfinite(s.diffusion) && std::abs(double(s.charge)) <= 40))
    throw std::invalid_argument("invalid valence or diffusivity");
}

inline void validate_port(const Port& p, std::size_t count) {
  if (!std::isfinite(p.potential) || (!p.blocking() && p.concentrations.size() != count))
    throw std::invalid_argument("invalid potential or boundary concentration count");
  for (double c : p.concentrations)
    if (!(c > 0 && std::isfinite(c))) throw std::invalid_argument("positive reservoir concentration required");
}

inline double checked(double x) {
  if (!std::isfinite(x)) throw std::range_error("nonfinite transport quantity");
  return x;
}

inline double log_ratio(double x, double y) {
  return std::abs(x-y)<.5*y ? std::log1p((x-y)/y) : std::log(x)-std::log(y);
}

// Convex mixing-energy remainder old*log(old/next) + next - old.
// The linear terms cancel. Resolve the quadratic term near equilibrium.
inline long double mixing_loss(double old, double next) {
  const long double delta = static_cast<long double>(next)-old;
  if (std::abs(delta) < .5L*old) {
    const long double r = delta/old;
    if (std::abs(r) < 1e-3L)
      return delta*r*(.5L+r*(-1.L/3+r*(.25L+r*(-.2L+r/6))));
    return old*(r-std::log1p(r));
  }
  return static_cast<long double>(old)*log_ratio(old,next)+delta;
}

// B(s), B(-s) and their derivatives with respect to s for s >= 0.
struct Bernoulli { double down, up, ddown, dup; };
inline Bernoulli bernoulli(double s) {
  if (s < .01) {
    const double square = s*s;
    const double a = 1+square*(1./12+square*(-1./720+square/30240));
    const double b = s*(1./6+square*(-1./180+square/5040));
    return {a-.5*s,a+.5*s,b-.5,b+.5};
  }
  const double t = std::exp(-s), d = -std::expm1(-s);
  const double up = s/d, down = up*t;
  return {down,up,(t-down)/d,(1-down)/d};
}

struct Flux {
  double value, left, right, derivative; // derivatives by c_left, c_right and z*(V_right-V_left)/VT
};

// The product D/dx is applied by the caller. Evaluate the upwind branch
// without exp(+|u|), retaining the concentration difference at small |u|.
inline Flux fitted(double left, double right, double u) {
  const double x = std::abs(checked(u));
  const double a = u>=0 ? left : right, c = u>=0 ? right : left;
  if (x > 700) {
    // 1-exp(-x) is unity to working precision. Split the exponential
    // so the concentration-weighted inflow can survive exp(-x) underflow.
    const double e = std::exp(-.5*x), attenuated = a*e, down = (x*e)*e;
    const double value = std::fma(-x,c,(x*e)*attenuated);
    const double du = std::fma((1-x)*e,attenuated,-c);
    if (u>=0) return {value,down,-x,du};
    return {-value,x,-down,du};
  }
  const auto b = bernoulli(x);
  const double difference = x < .5 ? (a-c)+std::expm1(-x)*a : std::fma(std::exp(-x),a,-c);
  const double value = b.up*difference;
  const double du = b.ddown*a-b.dup*c;
  if (u>=0) return {value,b.down,-b.up,du};
  return {-value,b.up,-b.down,du};
}

inline double norm(const Vector& v) {
  double out = 0;
  for (double x : v) out = std::max(out,std::abs(checked(x)));
  return out;
}

inline std::size_t size(std::size_t count, std::size_t intervals) {
  const auto limit = Vector().max_size();
  if (!count || count > (limit-4)/6 || intervals < 2 || intervals >= limit/(6*count+4)/(count+1))
    throw std::length_error("unresolved transport grid");
  return (count+1)*(intervals+1);
}
} // namespace detail

// Goldman constant-field flux across one segment. This standalone formula
// also admits zero concentrations. Voltage drop is right minus left.
inline double constant_field_flux(Species species, double left, double right, double drop,
                                  double length, double temperature = 298.15) {
  detail::validate_species(species);
  if (!(left >= 0 && right >= 0 && std::isfinite(left) && std::isfinite(right) &&
        std::isfinite(drop) && length > 0 && std::isfinite(length) && temperature > 0 && std::isfinite(temperature)))
    throw std::invalid_argument("invalid constant-field segment");
  const double vt = (gas_constant/faraday)*temperature;
  if (species.charge && !(vt > 0)) throw std::range_error("unresolved thermal voltage");
  const double jump = species.charge ? detail::checked(species.charge*(drop/vt)) : 0.;
  const auto flux = detail::fitted(left,right,jump).value;
  return detail::checked(static_cast<double>((static_cast<long double>(species.diffusion)/length)*flux));
}

// Monovalent, constant-field, zero-current voltage (right minus left).
inline double goldman_voltage(const std::vector<Species>& species, const Vector& left, const Vector& right,
                             double temperature = 298.15) {
  if (left.size()!=species.size() || right.size()!=species.size() || !(temperature > 0 && std::isfinite(temperature)))
    throw std::invalid_argument("invalid Goldman reservoirs");
  long double numerator = 0, denominator = 0, difference = 0;
  for (std::size_t k=0; k<species.size(); ++k) {
    const auto ion = species[k];
    detail::validate_species(ion);
    if (!(std::abs(ion.charge)==1 && left[k]>=0 && right[k]>=0 && std::isfinite(left[k]) && std::isfinite(right[k])))
      throw std::invalid_argument("monovalent Goldman law requires nonnegative concentrations");
    const long double a = ion.charge>0 ? left[k] : right[k];
    const long double b = ion.charge>0 ? right[k] : left[k];
    numerator += ion.diffusion*a;
    denominator += ion.diffusion*b;
    difference += ion.diffusion*(a-b);
  }
  if (!(numerator>0 && denominator>0)) throw std::domain_error("no finite Goldman reversal");
  const long double logarithm = std::abs(difference) < .5L*denominator
                                  ? std::log1p(difference/denominator)
                                  : std::log(numerator)-std::log(denominator);
  return detail::checked(static_cast<double>((gas_constant/faraday)*temperature*logarithm));
}

class Channel {
 public:
  // Profiles include both endpoints. Fixed charge density is in C/m^3.
  Channel(double length, std::vector<Species> species, Profiles initial,
          double left = 0, double right = 0, Vector fixed_charge = {}, surface::Medium medium = {})
      : species_(std::move(species)), fixed_(std::move(fixed_charge)),
        vt_(gas_constant*medium.temperature/faraday),
        epsilon_(surface::vacuum_permittivity*medium.relative_permittivity) {
    if (initial.size() != species_.size() || initial.empty() || initial.front().size()<3 ||
        !(length>0 && std::isfinite(length) && vt_>0 && epsilon_>0 && std::isfinite(vt_+epsilon_) &&
          std::isfinite(left) && std::isfinite(right)))
      throw std::invalid_argument("invalid channel or initial profiles");
    n_ = initial.front().size()-1;
    order_ = detail::size(species_.size(),n_);
    dx_ = length/n_;
    poisson_ = dx_*dx_/(epsilon_*vt_);
    if (!(poisson_ > 0 && std::isfinite(poisson_))) throw std::range_error("unresolved electrostatic scale");
    if (fixed_.empty()) fixed_.resize(n_+1);
    if (fixed_.size()!=n_+1) throw std::invalid_argument("wrong fixed-charge profile size");
    for (double q : fixed_) detail::checked(q);
    for (std::size_t k=0; k<species_.size(); ++k) {
      detail::validate_species(species_[k]);
      if (initial[k].size()!=n_+1) throw std::invalid_argument("inconsistent concentrations");
      for (double c : initial[k])
        if (!(c>0 && std::isfinite(c))) throw std::invalid_argument("positive initial concentrations required");
    }
    calx::linalg::Band laplace(n_+1,1,1);
    Vector rhs(n_+1);
    laplace(0,0) = laplace(n_,n_) = 1;
    rhs[n_] = (right-left)/vt_;
    for (std::size_t j=1; j<n_; ++j) {
      laplace(j,j) = 2;
      laplace(j,j-1) = laplace(j,j+1) = -1;
      rhs[j] = detail::checked(poisson_*density(initial,j));
    }
    const auto potential = calx::linalg::band_solve(laplace,rhs);
    state_ = snapshot(std::move(initial),potential,left,right,0.);
  }

  // Uniform initialization in the same mobile-species order as the bulk.
  static Channel from_bulk(const surface::Electrolyte& bulk, const Vector& diffusion,
                           double length, std::size_t intervals) {
    if (diffusion.size()!=bulk.ions().size()) throw std::invalid_argument("one diffusivity per bulk entry");
    detail::size(diffusion.size(),intervals);
    Profiles initial;
    std::vector<Species> species;
    for (std::size_t i=0; i<diffusion.size(); ++i) {
      const auto ion = bulk.ions()[i];
      species.push_back({ion.charge,diffusion[i]});
      initial.emplace_back(intervals+1,ion.amount*bulk.medium().solvent_density);
    }
    return Channel(length,std::move(species),std::move(initial),0,0,{},bulk.medium());
  }

  const State& state() const { return state_; }
  const std::vector<Species>& species() const { return species_; }
  const Vector& fixed_charge() const { return fixed_; }
  std::size_t intervals() const { return n_; }
  double spacing() const { return dx_; }
  double thermal_voltage() const { return vt_; }
  double permittivity() const { return epsilon_; }

  Report step(double dt, const Port& left, const Port& right, Options options = {}) {
    if (!(dt>0 && std::isfinite(state_.time+dt) && state_.time+dt>state_.time))
      throw std::invalid_argument("invalid time step or unresolved clock");
    return run(left,right,dt,options);
  }

  // Establish a stationary profile without advancing the clock. At least
  // one reservoir must fix the inventories of all mobile species.
  Report steady(const Port& left, const Port& right, Options options = {}) {
    if (left.blocking() && right.blocking()) throw std::invalid_argument("steady solve needs a reservoir");
    return run(left,right,0,options);
  }

  // Full PNP reversal across two prescribed reservoirs. This does not
  // modify the current channel state. The voltage bracket refers to V_R-V_L.
  double reversal(const Vector& left, const Vector& right, double low, double high, Options options = {}) const {
    if (left.empty() || right.empty() || !(low < high && std::isfinite(low) && std::isfinite(high)) ||
        std::none_of(species_.begin(),species_.end(),[](auto s) { return s.charge!=0; }))
      throw std::invalid_argument("reversal needs charged species, reservoirs and a voltage bracket");
    auto current = [&](double v) {
      auto cell = *this;
      return cell.steady({0,left},{v,right},options).current;
    };
    const double a = current(low), b = current(high);
    if (a==0) return low;
    if (b==0) return high;
    if (std::signbit(a)==std::signbit(b)) throw std::domain_error("current reversal is not bracketed");
    for (int i=0; i<100; ++i) {
      const double mid = std::midpoint(low,high);
      if (high-low <= options.tolerance*(vt_+std::abs(mid))) return mid;
      const double value = current(mid);
      if (value==0) return mid;
      if (std::signbit(value)==std::signbit(a)) low=mid;
      else high=mid;
    }
    throw std::runtime_error("unresolved current reversal");
  }

 private:
  std::vector<Species> species_;
  Vector fixed_;
  double vt_, epsilon_, dx_, poisson_;
  std::size_t n_, order_;
  State state_;

  std::size_t index(std::size_t j) const { return j*(species_.size()+1); }
  double weight(std::size_t j) const { return j==0 || j==n_ ? .5 : 1.; }

  double density(const Profiles& c, std::size_t j) const {
    long double rho = fixed_[j];
    for (std::size_t k=0; k<species_.size(); ++k)
      rho += static_cast<long double>(faraday)*species_[k].charge*c[k][j];
    return detail::checked(static_cast<double>(rho));
  }

  State snapshot(Profiles c, const Vector& u, double left, double right, double time) const {
    State out{};
    out.time = time;
    out.concentrations = std::move(c);
    out.potential.resize(n_+1);
    out.displacement.resize(n_+2);
    out.inventory.resize(species_.size());
    long double charge = 0, energy = 0;
    for (std::size_t j=0; j<=n_; ++j) {
      out.potential[j] = detail::checked(left+vt_*u[j]);
      charge += dx_*weight(j)*density(out.concentrations,j);
      if (j) {
        const double d = detail::checked(epsilon_*vt_*(u[j-1]-u[j])/dx_);
        out.displacement[j] = d;
        energy += .5L*dx_*d*d/epsilon_;
      }
    }
    out.potential.front() = left;
    out.potential.back() = right;
    out.displacement[0] = out.displacement[1]-.5*dx_*density(out.concentrations,0);
    out.displacement[n_+1] = out.displacement[n_]+.5*dx_*density(out.concentrations,n_);
    out.charge = {out.displacement[0],-out.displacement[n_+1]};
    out.charge_residual = detail::checked(static_cast<double>(charge+out.charge[0]+out.charge[1]));
    for (std::size_t k=0; k<species_.size(); ++k) {
      long double inventory = 0;
      for (std::size_t j=0; j<=n_; ++j) {
        const double amount = out.concentrations[k][j]*dx_*weight(j);
        inventory += amount;
        energy += static_cast<long double>(faraday)*vt_*amount*(std::log(out.concentrations[k][j])-1);
      }
      out.inventory[k] = detail::checked(static_cast<double>(inventory));
    }
    out.free_energy = detail::checked(static_cast<double>(energy-left*out.charge[0]-right*out.charge[1]));
    return out;
  }

  struct Trial {
    Vector residual, u;
    Profiles c;
  };

  Trial equations(const Vector& x, const Port& left, const Port& right, double dt, calx::linalg::Band* jac) const {
    Trial t{Vector(order_),Vector(n_+1),state_.concentrations};
    auto add = [&](std::size_t row, std::size_t col, double value) {
      if (jac) (*jac)(row,col) += detail::checked(value);
    };
    auto fixed = [&](std::size_t j) { return (j==0 && !left.blocking()) || (j==n_ && !right.blocking()); };
    for (std::size_t j=0; j<=n_; ++j) {
      const auto i = index(j);
      t.u[j] = x[i];
      for (std::size_t k=0; k<species_.size(); ++k) {
        const auto row = i+1+k;
        if (fixed(j)) {
          t.c[k][j] = (j ? right : left).concentrations[k];
          add(row,row,1.);
        } else {
          t.c[k][j] *= std::exp(x[row]);
          if (!(t.c[k][j]>0 && std::isfinite(t.c[k][j]))) throw std::range_error("unresolved log concentration");
        }
      }
      if (!j || j==n_) { add(i,i,1.); continue; }
      t.residual[i] = (x[i]-x[index(j-1)])+(x[i]-x[index(j+1)])-poisson_*density(t.c,j);
      add(i,i,2.);
      add(i,index(j-1),-1.);
      add(i,index(j+1),-1.);
      for (std::size_t k=0; k<species_.size(); ++k)
        add(i,i+1+k,-poisson_*faraday*species_[k].charge*t.c[k][j]);
    }
    for (std::size_t k=0; k<species_.size(); ++k) {
      const auto [z,diffusion] = species_[k];
      const double r = dt ? detail::checked(dt*diffusion/(dx_*dx_)) : 1.;
      if (!(r>0)) throw std::range_error("unresolved transport time scale");
      const double flux_scale = std::min(1.,r);
      const double mass_scale = dt ? std::min(1.,1/r) : 0.;
      const auto& c = t.c[k];
      if (dt) for (std::size_t j=0; j<=n_; ++j) if (!fixed(j)) {
        const auto row = index(j)+1+k;
        const double scale = weight(j)*mass_scale;
        t.residual[row] = scale*state_.concentrations[k][j]*std::expm1(x[row]);
        add(row,row,scale*c[j]);
      }
      for (std::size_t j=0; j<n_; ++j) {
        const auto f = detail::fitted(c[j],c[j+1],z*(t.u[j+1]-t.u[j]));
        const auto a = index(j), b = index(j+1);
        auto flux = [&](std::size_t row, double sign) {
          t.residual[row] += sign*f.value;
          add(row,a,-sign*z*f.derivative);
          add(row,b,sign*z*f.derivative);
          add(row,a+k+1,sign*f.left*c[j]);
          add(row,b+k+1,sign*f.right*c[j+1]);
        };
        if (!fixed(j)) flux(a+k+1,flux_scale);
        if (!fixed(j+1)) flux(b+k+1,-flux_scale);
      }
    }
    detail::norm(t.residual);
    return t;
  }

  Report diagnose(const State& next, const Vector& u, const Port& left, const Port& right,
                  double dt, std::size_t iterations, double correction) const {
    Report r;
    r.iterations = iterations;
    r.correction = correction;
    r.flux = Profiles(species_.size(),Vector(n_+2));
    r.ionic_current.resize(n_+2);
    r.displacement_current.resize(n_+2);
    r.total_current.resize(n_+2);
    const double rt = faraday*vt_;
    long double numerical = 0, dissipation = 0, power = 0;
    for (std::size_t k=0; k<species_.size(); ++k) {
      const auto [z,diffusion] = species_[k];
      auto& flux = r.flux[k];
      const auto& c = next.concentrations[k];
      const auto& old = state_.concentrations[k];
      for (std::size_t j=0; j<n_; ++j) {
        const double jump = z*(u[j+1]-u[j]);
        flux[j+1] = detail::checked(diffusion/dx_*detail::fitted(c[j],c[j+1],jump).value);
        dissipation += static_cast<long double>(rt)*flux[j+1]*(detail::log_ratio(c[j],c[j+1])-jump);
      }
      // Half volumes at the ports also store material after a boundary change.
      if (!left.blocking()) flux[0] = flux[1]+(dt ? .5*dx_*(c[0]-old[0])/dt : 0.);
      if (!right.blocking()) flux[n_+1] = flux[n_]-(dt ? .5*dx_*(c[n_]-old[n_])/dt : 0.);
      power += flux[0]*(rt*std::log(c[0])+z*faraday*left.potential)
             - flux[n_+1]*(rt*std::log(c[n_])+z*faraday*right.potential);
      long double difference = 0;
      if (dt) for (std::size_t j=0; j<=n_; ++j) {
        difference += weight(j)*(c[j]-old[j]);
        numerical += rt*dx_*weight(j)*detail::mixing_loss(old[j],c[j]);
      }
      const double rate = dt ? static_cast<double>(difference*dx_/dt) : 0.;
      r.material_residual.push_back(detail::checked(rate-flux[0]+flux[n_+1]));
      for (std::size_t j=0; j<=n_+1; ++j) r.ionic_current[j] += faraday*z*flux[j];
    }
    for (std::size_t j=0; j<=n_+1; ++j) {
      if (dt) {
        const double delta = next.displacement[j]-state_.displacement[j];
        r.displacement_current[j] = delta/dt;
        if (j && j<=n_) numerical += .5L*dx_*delta*delta/epsilon_;
      }
      r.total_current[j] = detail::checked(r.ionic_current[j]+r.displacement_current[j]);
    }
    r.current = r.total_current.front();
    for (double current : r.total_current)
      r.current_defect = std::max(r.current_defect,std::abs(detail::checked(current-r.current)));
    r.dissipation = detail::checked(static_cast<double>(dissipation));
    r.reservoir_power = detail::checked(static_cast<double>(power));
    if (dt) {
      const double work = r.reservoir_power*dt-state_.charge[0]*(left.potential-state_.potential[0])
                        - state_.charge[1]*(right.potential-state_.potential[n_]);
      const double change = next.free_energy-state_.free_energy;
      const double heat = r.dissipation*dt, loss = static_cast<double>(numerical);
      r.energy = EnergyBalance{work,change,heat,loss,detail::checked(work-change-heat-loss)};
    }
    return r;
  }

  Report run(const Port& left, const Port& right, double dt, Options options) {
    detail::validate_port(left,species_.size());
    detail::validate_port(right,species_.size());
    if (!(options.max_iterations && options.tolerance>0 && options.tolerance<1))
      throw std::invalid_argument("invalid PNP iteration controls");
    const double target = detail::checked((right.potential-left.potential)/vt_);
    const double old = (state_.potential[n_]-state_.potential[0])/vt_;
    Vector x(order_), trial(order_);
    for (std::size_t j=1; j<n_; ++j)
      x[index(j)] = (state_.potential[j]-state_.potential[0])/vt_+(target-old)*j/n_;
    x[index(n_)] = target;

    // Node-major variables [reduced voltage, log(c_new/c_old) for each species].
    // A single banded factorization couples all ion currents and Poisson rows.
    const std::size_t width = 2*species_.size()+1;
    for (std::size_t it=0; ; ++it) {
      calx::linalg::Band jac(order_,width,width);
      auto values = equations(x,left,right,dt,&jac);
      const auto factor = calx::linalg::band_lu(std::move(jac));
      const auto correction = calx::linalg::band_solve(factor,values.residual);
      const double norm = detail::norm(correction);
      if (norm <= options.tolerance) {
        // One last correction reduces cancellation errors in currents obtained
        // from tiny differences of successive displacements.
        for (std::size_t i=0; i<order_; ++i) trial[i] = x[i]-correction[i];
        trial[0] = 0;
        trial[index(n_)] = target;
        auto final = equations(trial,left,right,dt,nullptr);
        auto next = snapshot(std::move(final.c),final.u,left.potential,right.potential,state_.time+dt);
        auto report = diagnose(next,final.u,left,right,dt,it,norm);
        state_ = std::move(next);
        return report;
      }
      if (it==options.max_iterations) throw std::runtime_error("PNP iteration budget exhausted");
      bool accepted = false;
      for (double scale=std::min(1.,8/norm); scale>1e-13; scale*=.5) {
        for (std::size_t i=0; i<order_; ++i) trial[i] = x[i]-scale*correction[i];
        trial[0] = 0;
        trial[index(n_)] = target;
        try {
          auto candidate = equations(trial,left,right,dt,nullptr);
          const auto damped = calx::linalg::band_solve(factor,candidate.residual);
          if (detail::norm(damped)<(1.-1e-4*scale)*norm) {
            x.swap(trial);
            accepted = true;
            break;
          }
        } catch (const std::range_error&) {
          // A shorter step can return the concentrations to numerical range.
        }
      }
      if (!accepted) throw std::runtime_error("PNP residual did not decrease");
    }
  }
};

} // namespace chemistry::solutions::transport
