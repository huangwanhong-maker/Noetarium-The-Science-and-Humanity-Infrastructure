// Planar O + n e- <-> R, finite heterogeneous rates and independent diffusion.
// All units SI. Positive current oxidizes R and releases O into the solution.
#pragma once

#include <chemistry/electrochemistry/cell.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace chemistry::electrochemistry {

struct RedoxCouple {
  double formal_potential = 0;       // V
  double diffusion_oxidized = 1e-9, diffusion_reduced = 1e-9; // m^2/s
  double bulk_oxidized = 1, bulk_reduced = 0;               // mol/m^3
  double rate = 1e-3;                // standard interfacial rate, m/s
  double alpha = 0.5;                // anodic transfer coefficient
  double temperature = 298.15;       // K
  int electrons = 1;
  double resistance = 0;             // ohm m^2, uncompensated
  double capacitance = 0;            // F/m^2, constant differential capacitance
};

enum class FarBoundary { reservoir, blocking };

struct CurrentSample {
  double time, applied, local;                  // end of step, s and V
  double current, faradaic, capacitive;         // A/m^2
  double surface_oxidized, surface_reduced;     // mol/m^3
  double charge, faradaic_charge, capacitive_charge; // cumulative C/m^2
  double amount_oxidized, amount_reduced;       // in diffusion region, mol/m^2
  double supplied_oxidized, supplied_reduced;   // net from reservoir, mol/m^2
};

namespace voltammetry_detail {

inline void validate_couple(const RedoxCouple& c, FarBoundary boundary, double vt) {
  if (!(c.diffusion_oxidized > 0 && c.diffusion_reduced > 0 && c.bulk_oxidized >= 0 && c.bulk_reduced >= 0 &&
        c.rate >= 0 && c.alpha > 0 && c.alpha < 1 && c.resistance >= 0 && c.capacitance >= 0 &&
        std::isfinite(c.diffusion_oxidized+c.diffusion_reduced+c.bulk_oxidized+c.bulk_reduced) &&
        std::isfinite(c.rate+c.resistance+c.capacitance) && std::isfinite(c.formal_potential) &&
        vt > 0 && std::isfinite(vt) &&
        (boundary == FarBoundary::reservoir || boundary == FarBoundary::blocking)))
    throw std::invalid_argument("invalid redox couple or far boundary");
}

// Backward Euler finite volumes. Eliminate from the far boundary to obtain
// c[i] = rhs[i] + factor[i]*c[i-1]. For an inward flux q at the electrode,
// c[0] = free + response*q, c_surface = free + (response+dx/(2D))*q.
struct Layer {
  double diffusion, bulk;
  std::vector<double> values, rhs, factor;
  double free = 0, surface_response = 0, fraction = 0; // surface_response has units s/m

  Layer(std::size_t cells, double d, double c)
      : diffusion(d), bulk(c), values(cells,c), rhs(cells), factor(cells) {}

  void prepare(double dx, double dt, FarBoundary boundary) {
    const double r = (diffusion/dx)*(dt/dx);
    if (!(r > 0 && std::isfinite(4*r))) throw std::range_error("unresolved diffusion number");
    // Keep 1-factor explicitly in the recurrence for large r.
    double complement = boundary == FarBoundary::reservoir ? 2. : 0.;
    double next = complement*bulk;
    for (std::size_t i = values.size()-1; i > 0; --i) {
      const double extra = 1+r*complement, inv = 1/(r+extra);
      factor[i] = r*inv;
      complement = extra*inv;
      rhs[i] = (values[i]+r*next)*inv;
      next = rhs[i];
    }
    const double inv = 1/(1+r*complement);
    free = (values[0]+r*next)*inv;
    const double response = (dt/dx)*inv;
    surface_response = response+0.5*dx/diffusion;
    fraction = response/surface_response;
    if (!(free >= 0 && std::isfinite(free) && response > 0 && surface_response > 0 && std::isfinite(surface_response)))
      throw std::range_error("unresolved diffusion layer");
  }

  // Interpolate between free and surface concentrations to avoid subtracting
  // two nearly equal numbers when the reacting species is depleted.
  std::pair<double,double> reconstruct(double surface, double dx, double dt, FarBoundary boundary) {
    rhs[0] = std::lerp(free,surface,fraction);
    double amount = rhs[0];
    for (std::size_t i = 1; i < values.size(); ++i) {
      rhs[i] += factor[i]*rhs[i-1];
      amount += rhs[i];
    }
    const double supplied = boundary == FarBoundary::reservoir ? (2*diffusion/dx)*dt*(bulk-rhs.back()) : 0.;
    return {amount*dx,supplied};
  }
};

struct Reaction {
  double flux, ox, red;
};

// Insert the linear surface responses into the concentration form of
// Butler-Volmer. Divide by the larger exponential first. The resulting
// nonnegative expressions for both surface concentrations avoid cancellation.
inline Reaction transfer(const RedoxCouple& couple, double vt, double voltage, const Layer& o, const Layer& r) {
  if (couple.rate == 0) return {0,o.free,r.free};
  const double z = (voltage-couple.formal_potential)/vt;
  const double anodic = z >= 0 ? 1. : std::exp(z);
  const double cathodic = z >= 0 ? std::exp(-z) : 1.;
  const double weight = std::exp(z >= 0 ? -couple.alpha*z : (1-couple.alpha)*z);
  const double scale = std::max(couple.rate,1.);
  const double k = couple.rate/scale, w = weight/scale;
  const double denom = w+k*(anodic*r.surface_response+cathodic*o.surface_response);
  const double drive = std::abs(z) < 0.5 ?
      r.free-o.free+(z >= 0 ? -std::expm1(-z)*o.free : std::expm1(z)*r.free) :
      anodic*r.free-cathodic*o.free;
  const double shared = k*(o.free*r.surface_response+r.free*o.surface_response);
  const double ox = (w*o.free+anodic*shared)/denom;
  const double red = (w*r.free+cathodic*shared)/denom;
  const double flux = k*drive/denom;
  if (!(denom > 0 && std::isfinite(denom) && std::isfinite(flux) && ox >= 0 && red >= 0 && std::isfinite(ox+red)))
    throw std::range_error("unresolved kinetic response");
  return {flux,ox,red};
}

} // namespace voltammetry_detail

// Supply the voltage at the END of each interval. The initial local voltage
// sets the charge reference of the double layer. Both solutions start uniform.
class KineticScan {
 public:
  KineticScan(RedoxCouple couple, double depth, std::size_t cells, double initial_local_voltage,
              FarBoundary boundary = FarBoundary::reservoir)
      : couple_(couple), boundary_(boundary), initial_(initial_local_voltage), local_(initial_),
        vt_(thermal_voltage(couple.temperature,couple.electrons)),
        dx_(validate(couple,depth,cells,initial_,boundary,vt_)),
        o_(cells,couple.diffusion_oxidized,couple.bulk_oxidized), r_(cells,couple.diffusion_reduced,couple.bulk_reduced) {}

  double cell_width() const { return dx_; }
  double time() const { return time_; }
  double local_voltage() const { return local_; }
  // Cell averages, ordered from the electrode. Views expire on the next step.
  std::span<const double> oxidized() const { return o_.values; }
  std::span<const double> reduced() const { return r_.values; }

  CurrentSample step(double applied, double dt) {
    const double end = time_+dt;
    if (!(dt > 0 && std::isfinite(end) && end > time_ && std::isfinite(applied)))
      throw std::invalid_argument("invalid potential or time step");
    o_.prepare(dx_,dt,boundary_);
    r_.prepare(dx_,dt,boundary_);
    const double voltage = interface_voltage(applied,dt);
    const auto reaction = voltammetry_detail::transfer(couple_,vt_,voltage,o_,r_);
    const double jf = couple_.electrons*faraday*reaction.flux;
    const double jc = couple_.capacitance*((voltage-local_)/dt);
    const double current = jf+jc;
    const double drop = couple_.resistance*current;
    if (!(std::isfinite(current) && std::isfinite(drop) &&
          std::abs(voltage-applied+drop) <= 1e-10*std::max({vt_,std::abs(applied),std::abs(voltage)})))
      throw std::range_error("unresolved interface voltage or current");

    const auto [amount_o,in_o] = o_.reconstruct(reaction.ox,dx_,dt,boundary_);
    const auto [amount_r,in_r] = r_.reconstruct(reaction.red,dx_,dt,boundary_);
    const double qf = qf_+dt*jf, qc = couple_.capacitance*(voltage-initial_);
    const double supplied_o = supplied_o_+in_o, supplied_r = supplied_r_+in_r;
    if (!(std::isfinite(qf) && std::isfinite(qc) && std::isfinite(qf+qc) &&
          std::isfinite(supplied_o) && std::isfinite(supplied_r) && std::isfinite(amount_o+amount_r)))
      throw std::range_error("unresolved charge or material balance");

    // Commit only after the kinetics, circuit and both layers have succeeded.
    o_.values.swap(o_.rhs);
    r_.values.swap(r_.rhs);
    time_ = end;
    local_ = voltage;
    qf_ = qf;
    supplied_o_ = supplied_o;
    supplied_r_ = supplied_r;
    return {end,applied,voltage,current,jf,jc,reaction.ox,reaction.red,qf+qc,qf,qc,
            amount_o,amount_r,supplied_o,supplied_r};
  }

 private:
  RedoxCouple couple_;
  FarBoundary boundary_;
  double initial_, local_, vt_, dx_;
  voltammetry_detail::Layer o_, r_;
  double time_ = 0, qf_ = 0, supplied_o_ = 0, supplied_r_ = 0;

  static double validate(const RedoxCouple& c, double depth, std::size_t cells, double initial,
                         FarBoundary boundary, double vt) {
    voltammetry_detail::validate_couple(c,boundary,vt);
    if (!(cells >= 2 && depth > 0 && std::isfinite(depth) && depth/cells > 0 && std::isfinite(initial)))
      throw std::invalid_argument("invalid initial voltage or finite-volume grid");
    return depth/cells;
  }

  double interface_voltage(double applied, double dt) const {
    if (couple_.resistance == 0) return applied;
    const double rc = couple_.resistance*(couple_.capacitance/dt);
    if (!std::isfinite(rc)) throw std::range_error("unresolved double-layer time scale");
    const double base = std::lerp(applied,local_,rc/(1+rc));
    const double gain = (couple_.resistance/(1+rc))*couple_.electrons*faraday;
    // Rearranged implicit circuit: E = base - gain*q(E). Since q increases
    // with E, evaluating that right hand side at base brackets the root.
    const auto target = [&](double voltage) {
      const double flux = voltammetry_detail::transfer(couple_,vt_,voltage,o_,r_).flux;
      const double value = base-gain*flux;
      if (!std::isfinite(value)) throw std::range_error("unresolved uncompensated resistance");
      return value;
    };
    const double other = target(base);
    double lo = std::min(base,other), hi = std::max(base,other);
    for (int i = 0; i < 160; ++i) {
      const double mid = std::midpoint(lo,hi);
      if (mid == lo || mid == hi) break;
      const double trial = target(mid);
      if (trial == mid) return mid;
      if (trial > mid) lo = mid;
      else hi = mid;
    }
    return std::abs(lo-target(lo)) <= std::abs(hi-target(hi)) ? lo : hi;
  }
};

// Small-signal impedance at Nernst equilibrium. exp(+i omega t) convention,
// omega in rad/s, result in ohm m^2. Infinite depth gives planar Warburg
// diffusion. At finite depth each species has its own diffusion time.
inline std::complex<double> impedance(const RedoxCouple& c, double angular_frequency,
                                      double depth = std::numeric_limits<double>::infinity(),
                                      FarBoundary boundary = FarBoundary::reservoir) {
  using Complex = std::complex<double>;
  const double vt = thermal_voltage(c.temperature,c.electrons);
  voltammetry_detail::validate_couple(c,boundary,vt);
  if (!(angular_frequency > 0 && std::isfinite(angular_frequency) && depth > 0 &&
        (c.rate > 0 ? (c.bulk_oxidized > 0 && c.bulk_reduced > 0) : c.capacitance > 0)))
    throw std::invalid_argument("impedance: need positive frequency, depth and a conducting equilibrium");
  const Complex root = std::sqrt(Complex(0,angular_frequency));
  const auto diffusion = [&](double d) {
    const double scale = std::sqrt(d);
    const double u = root.real()*(depth/scale);
    Complex factor = 1;
    if (u < 22) {
      // tanh(u+iu) differs from 1 by below double precision for u >= 22.
      factor = std::tanh(Complex(u,u));
      if (boundary == FarBoundary::blocking) factor = 1./factor;
    }
    return factor/(root*scale);
  };
  Complex admittance(0,angular_frequency*c.capacitance);
  if (c.rate > 0) {
    const double exchange = c.rate*std::pow(c.bulk_oxidized,c.alpha)*std::pow(c.bulk_reduced,1-c.alpha);
    const auto transport = diffusion(c.diffusion_oxidized)/c.bulk_oxidized+
                           diffusion(c.diffusion_reduced)/c.bulk_reduced;
    const auto faradaic = (vt/(c.electrons*faraday))*(1/exchange+transport);
    if (!(exchange > 0 && std::isfinite(exchange) && std::isfinite(std::abs(faradaic)) && faradaic.real() > 0))
      throw std::range_error("impedance: unresolved charge transfer or diffusion");
    admittance += 1./faradaic;
  }
  if (!(std::abs(admittance) > 0 && std::isfinite(std::abs(admittance))))
    throw std::range_error("impedance: unresolved interface admittance");
  const auto z = c.resistance+1./admittance;
  if (!std::isfinite(std::abs(z))) throw std::range_error("impedance: overflow");
  return z;
}

} // namespace chemistry::electrochemistry
