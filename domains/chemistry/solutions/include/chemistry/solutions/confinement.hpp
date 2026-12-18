// Electrolyte in a planar slit in diffusive equilibrium with a bulk reservoir.
// Full nonlinear finite-volume solution and a uniform Donnan approximation.
#pragma once
#include <chemistry/solutions/interface.hpp>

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

namespace chemistry::solutions::surface {

enum class Control { charge, potential };

struct Boundary {
  Surface wall;
  Control control = Control::charge;
  double value = 0; // electronic charge in C/m^2 or reaction potential in V
};

struct Plate {
  double potential, diffuse_potential, ph;
  double total_charge, electronic_charge; // C/m^2
  SiteState sites;
};

struct DonnanState {
  double potential, disjoining_pressure, charge_residual; // V, Pa, C/m^2
  std::array<Plate,2> plates;
  std::vector<double> concentrations; // mol/m^3 in reservoir order
};

struct SlitOptions {
  std::size_t intervals = 256;      // even, includes a midpoint
  std::size_t max_iterations = 80;
  double tolerance = 1e-11;         // scaled Newton correction
};

using CapacitanceMatrix = std::array<std::array<double,2>,2>;

struct Slit {
  double width;                       // m between diffuse planes
  std::array<Plate,2> plates;          // left, right
  std::vector<double> potential;       // V from left to right, includes endpoints
  std::vector<double> field;           // along positive x in V/m
  std::vector<double> pressure;        // osmotic excess minus Maxwell stress, Pa
  std::vector<double> excess;          // mol/m^2, integrated over the gap
  double disjoining_pressure;          // midpoint value, Pa
  double pressure_deviation;           // maximum deviation from midpoint, Pa
  double charge_residual;              // wall + fluid charge per m^2
  double maximum_residual;             // maximum independent nodal flux imbalance, C/m^2
  double compact_residual;             // maximum compact voltage mismatch, V
  std::size_t iterations;
  std::optional<CapacitanceMatrix> capacitance; // d(electronic charge_i)/dV_j, F/m^2
};

namespace confinement_detail {
using Vector = std::vector<double>;

inline bool pinned(const Boundary& plate) {
  return plate.control == Control::potential && std::isinf(plate.wall.stern_capacitance);
}

struct WallResponse {
  Plate state;
  double capacitance; // -d(total charge)/d(diffuse potential) at fixed control
};

inline WallResponse boundary(const Electrolyte& bulk, const Boundary& bc, double diffuse,
                             std::optional<double> flux = {}) {
  const auto& wall = bc.wall;
  const double cs = wall.stern_capacitance;
  const double scale = bulk.thermal_voltage()*std::numbers::ln10;
  const auto ph = [&](double v) { return bulk.ph()+v/scale; };
  const auto sites = [&](double v) { return detail::binding(wall,ph(v),bulk.thermal_voltage()); };
  if (bc.control == Control::potential) {
    const double v = bc.value;
    const double q = flux ? *flux : cs*(v-diffuse);
    auto state = sites(v);
    const double electronic = q-wall.fixed_charge-state.charge;
    if (!std::isfinite(electronic)) throw std::range_error("electrode charge overflow");
    return {{v,diffuse,ph(v),q,electronic,std::move(state)},pinned(bc) ? 0. : cs};
  }
  // Eliminate the reaction potential for prescribed electronic charge.
  // The interval spans complete deprotonation through complete protonation.
  const double permanent = bc.value+wall.fixed_charge;
  double lo = permanent, hi = permanent;
  for (const auto& s : wall.sites) {
    lo += faraday*s.density*(s.charge-static_cast<int>(s.pka.size()));
    hi += faraday*s.density*s.charge;
  }
  if (!std::isfinite(lo) || !std::isfinite(hi)) throw std::overflow_error("surface inventory overflow");
  if (std::isfinite(cs)) {
    for (int i=0; i<1100; ++i) {
      const double mid = std::midpoint(lo,hi);
      if (mid == lo || mid == hi) break;
      const double residual = mid-permanent-sites(diffuse+mid/cs).charge;
      if (residual == 0) { lo = hi = mid; break; }
      if (residual < 0) lo = mid;
      else hi = mid;
    }
  }
  const double v = diffuse+std::midpoint(lo,hi)/cs;
  auto state = sites(v);
  const double q = permanent+state.charge;
  if (std::isfinite(cs) && std::abs(q-std::midpoint(lo,hi)) > 1e-11*std::max(1.,std::abs(q)))
    throw std::range_error("unresolved compact boundary");
  const double cap = state.capacitance/(1+state.capacitance/cs);
  return {{v,diffuse,ph(v),q,bc.value,std::move(state)},cap};
}

struct Fluid {
  double source = 0, derivative = 0, osmotic = 0; // dimensionless g, dg/dy, excess pressure
};

struct Problem {
  const Electrolyte& bulk;
  std::array<const Boundary*,2> bc;
  double vt, length, capacitance, charge_scale, pressure_scale;
  int max_valence = 0;

  Problem(const Electrolyte& solution, double width, const Boundary& left, const Boundary& right)
      : bulk(solution), bc{&left,&right}, vt(bulk.thermal_voltage()), length(width/bulk.debye_length()),
        capacitance(bulk.permittivity()/bulk.debye_length()), charge_scale(capacitance*vt),
        pressure_scale(charge_scale*vt/bulk.debye_length()) {
    if (!(length > 0 && charge_scale > 0 && pressure_scale > 0 && std::isfinite(length+charge_scale+pressure_scale)))
      throw std::invalid_argument("unresolved slit or screening scale");
    for (const auto* plate : bc) {
      detail::validate_surface(plate->wall);
      if (!std::isfinite(plate->value) || (plate->control != Control::charge && plate->control != Control::potential))
        throw std::invalid_argument("unknown plate control or value");
    }
    for (const auto& ion : bulk.ions())
      if (ion.amount) max_valence = std::max(max_valence,std::abs(ion.charge));
  }

  // y'' = g(y) in units of the Debye length and thermal voltage.
  Fluid fluid(double y) const {
    if (!(std::abs(y)*max_valence <= 700)) throw std::range_error("slit Boltzmann factor overflow");
    Fluid out;
    for (auto [m,z] : bulk.ions()) if (m && z) {
      const double w = m*z*z/(2*bulk.ionic_strength()), x = -z*y;
      out.source += w*y*detail::exprel(x);
      out.derivative += w*std::exp(x);
      out.osmotic += .5*w*y*y*detail::second(x);
    }
    return out;
  }
};

struct Equations {
  std::vector<Fluid> fluid;
  Vector residual, local, coupling;
  Equations(const Problem& p, const Vector& y)
      : fluid(y.size()), residual(y.size()), local(y.size()),
        coupling(y.size()-1,(y.size()-1)/p.length) {
    const auto n = y.size()-1;
    const double h = p.length/n;
    for (std::size_t i=0; i<=n; ++i) {
      fluid[i] = p.fluid(y[i]);
      const double weight = (i==0 || i==n) ? .5*h : h;
      residual[i] = weight*fluid[i].source;
      local[i] = weight*fluid[i].derivative;
      const double left = i ? y[i]-y[i-1] : 0;
      const double right = i<n ? y[i]-y[i+1] : 0;
      residual[i] += (left+right)/h;
    }
    for (int side=0; side<2; ++side) {
      const auto i = side ? n : 0;
      const auto& bc = *p.bc[side];
      if (pinned(bc)) {
        // Fixed-potential node has zero Newton correction. Move its
        // conductance to its neighbor to preserve the symmetric system.
        residual[i] = 0;
        local[i] = 1;
        local[side ? n-1 : 1] += 1/h;
        coupling[side ? n-1 : 0] = 0;
      } else {
        const auto wall = boundary(p.bulk,bc,y[i]*p.vt);
        residual[i] -= wall.state.total_charge/p.charge_scale;
        local[i] += wall.capacitance/p.capacitance;
      }
    }
    for (double value : residual) {
      if (!std::isfinite(value)) throw std::range_error("nonfinite slit residual");
    }
  }

  // Solve the positive tridiagonal Jacobian. Keep the local contribution
  // in the Schur complement separate from the large grid conductance.
  Vector solve(Vector rhs) const {
    const std::size_t n = coupling.size();
    Vector ratio(n);
    double carry = 0;
    for (std::size_t i=0; i<=n; ++i) {
      const double shunt = local[i]+carry;
      const double pivot = i<n ? shunt+coupling[i] : shunt;
      if (!(pivot > 0 && std::isfinite(pivot))) throw std::range_error("unresolved slit Jacobian");
      rhs[i] /= pivot;
      if (i<n) {
        ratio[i] = coupling[i]/pivot;
        carry = shunt*ratio[i];
        rhs[i+1] += coupling[i]*rhs[i];
      }
    }
    for (std::size_t i=n; i-- > 0;) rhs[i] += ratio[i]*rhs[i+1];
    return rhs;
  }
};

inline CapacitanceMatrix response(const Problem& p, const Slit& state, const Equations& eq) {
  CapacitanceMatrix matrix{};
  const auto n = eq.residual.size()-1;
  const double h = p.length/n;
  for (int j=0; j<2; ++j) {
    Vector rhs(n+1);
    if (pinned(*p.bc[j])) {
      rhs[j ? n : 0] = 1;
      rhs[j ? n-1 : 1] = 1/h;
    } else rhs[j ? n : 0] = p.bc[j]->wall.stern_capacitance/p.capacitance;
    const auto dy = eq.solve(std::move(rhs));
    for (int i=0; i<2; ++i) {
      const auto k = i ? n : 0;
      const double direct = i==j ? 1. : 0.;
      // Flux avoids cancellation in Cs*(dV-dVd) for large compact capacitance.
      const double supported = p.capacitance*((dy[k]-dy[i ? n-1 : 1])/h+.5*h*eq.fluid[k].derivative*dy[k]);
      matrix[i][j] = supported+state.plates[i].sites.capacitance*direct;
      if (!std::isfinite(matrix[i][j])) throw std::range_error("nonfinite slit capacitance");
    }
  }
  return matrix;
}

inline Slit report(const Problem& p, const Vector& y, std::size_t iterations, double width) {
  const auto n = y.size()-1;
  const double h = p.length/n, dx = width/n;
  const Equations eq(p,y);
  Slit result{};
  result.width = width;
  result.iterations = iterations;
  for (std::size_t i=1; i<n; ++i)
    result.maximum_residual = std::max(result.maximum_residual,std::abs(eq.residual[i])*p.charge_scale);
  result.potential.resize(n+1);
  result.pressure.resize(n+1);
  result.field.resize(n+1);
  std::vector<long double> excess(p.bulk.ions().size());
  for (int side=0; side<2; ++side) {
    const auto i = side ? n : 0;
    const double flux = p.charge_scale*((y[i]-y[side ? n-1 : 1])/h+.5*h*eq.fluid[i].source);
    // Recover stiff compact layers from flux. For a small capacitance
    // the directly resolved voltage drop is better conditioned.
    if (p.bc[side]->wall.stern_capacitance >= p.capacitance)
      result.plates[side] = boundary(p.bulk,*p.bc[side],p.vt*y[i],flux).state;
    else
      result.plates[side] = boundary(p.bulk,*p.bc[side],p.vt*y[i]).state;
    const auto& w = result.plates[side];
    result.maximum_residual = std::max(result.maximum_residual,std::abs(flux-w.total_charge));
    const double error = w.potential-w.diffuse_potential-w.total_charge/p.bc[side]->wall.stern_capacitance;
    result.compact_residual = std::max(result.compact_residual,std::abs(error));
    result.field[i] = (side ? -1. : 1.)*w.total_charge/p.bulk.permittivity();
  }
  for (std::size_t i=0; i<=n; ++i) {
    result.potential[i] = p.vt*y[i];
    if (i && i<n) result.field[i] = p.vt*(y[i-1]-y[i+1])/(2*dx);
    const double e = result.field[i];
    result.pressure[i] = p.pressure_scale*eq.fluid[i].osmotic-.5*p.bulk.permittivity()*e*e;
    if (!std::isfinite(result.pressure[i])) throw std::range_error("nonfinite slit stress");
    for (std::size_t k=0; k<excess.size(); ++k) {
      const auto [m,z] = p.bulk.ions()[k];
      if (m && z) excess[k] += (i==0 || i==n ? .5L : 1.L)*std::expm1(-z*y[i]);
    }
  }
  result.disjoining_pressure = result.pressure[n/2];
  for (double value : result.pressure)
    result.pressure_deviation = std::max(result.pressure_deviation,std::abs(value-result.disjoining_pressure));
  long double charge = result.plates[0].total_charge+result.plates[1].total_charge;
  for (std::size_t k=0; k<excess.size(); ++k) {
    const auto [m,z] = p.bulk.ions()[k];
    const double amount = static_cast<double>(excess[k]*dx*p.bulk.medium().solvent_density*m);
    if (!std::isfinite(amount)) throw std::range_error("nonfinite confined excess");
    result.excess.push_back(amount);
    charge += faraday*z*amount;
  }
  result.charge_residual = static_cast<double>(charge);
  if (!std::isfinite(result.charge_residual)) throw std::range_error("nonfinite slit charge");
  if (p.bc[0]->control == Control::potential && p.bc[1]->control == Control::potential)
    result.capacitance = response(p,result,eq);
  return result;
}
} // namespace confinement_detail

// Uniform approximation for strongly overlapping layers, with charge
// regulation and compact layers retained at the two walls.
inline DonnanState donnan(const Electrolyte& bulk, double width, const Boundary& left, const Boundary& right) {
  using namespace confinement_detail;
  const Problem p(bulk,width,left,right);
  if (pinned(left) || pinned(right))
    throw std::invalid_argument("uniform model requires charge control or a finite compact capacitance");
  auto residual = [&](double y) {
    const auto a = boundary(bulk,left,p.vt*y), b = boundary(bulk,right,p.vt*y);
    return p.length*p.fluid(y).source-(a.state.total_charge+b.state.total_charge)/p.charge_scale;
  };
  double y = 0;
  const double r0 = residual(0);
  if (r0 != 0) {
    const double sign = r0 < 0 ? 1. : -1., limit = 699./p.max_valence;
    double lo = 0, hi = 1;
    while (sign*residual(sign*hi) < 0) {
      if (hi == limit) throw std::range_error("Donnan solution outside Boltzmann range");
      hi = std::min(2*hi,limit);
    }
    for (int i=0; i<1100; ++i) {
      const double mid = std::midpoint(lo,hi);
      if (mid == lo || mid == hi) break;
      const double test = sign*residual(sign*mid);
      if (test == 0) { lo = hi = mid; break; }
      if (test < 0) lo = mid;
      else hi = mid;
    }
    y = sign*std::midpoint(lo,hi);
  }
  const double v = p.vt*y;
  DonnanState result{v,p.pressure_scale*p.fluid(y).osmotic,0,
                     {boundary(bulk,left,v).state,boundary(bulk,right,v).state},{}};
  const double required = p.charge_scale*p.length*p.fluid(y).source;
  // Recover the total charge of a voltage-controlled compact layer from
  // neutrality. Subtracting nearly equal plane voltages can lose it entirely.
  const bool stiff_left = left.control == Control::potential && left.wall.stern_capacitance >= p.capacitance;
  const bool stiff_right = right.control == Control::potential && right.wall.stern_capacitance >= p.capacitance;
  if (stiff_left && stiff_right) {
    const double l = left.wall.stern_capacitance, r = right.wall.stern_capacitance;
    const double offset = (left.value-right.value)/(1/l+1/r);
    result.plates[0] = boundary(bulk,left,v,offset+required/(1+r/l)).state;
    result.plates[1] = boundary(bulk,right,v,-offset+required/(1+l/r)).state;
  } else if (stiff_left) {
    result.plates[0] = boundary(bulk,left,v,required-result.plates[1].total_charge).state;
  } else if (stiff_right) {
    result.plates[1] = boundary(bulk,right,v,required-result.plates[0].total_charge).state;
  }
  for (int i=0; i<2; ++i) {
    const auto& w = result.plates[i];
    const double error = w.potential-v-w.total_charge/p.bc[i]->wall.stern_capacitance;
    if (!(std::abs(error) <= 1e-10*(p.vt+std::abs(v)+std::abs(w.potential))))
      throw std::range_error("unresolved uniform compact voltage");
  }
  result.charge_residual = result.plates[0].total_charge+result.plates[1].total_charge-required;
  if (!std::isfinite(result.disjoining_pressure) || !std::isfinite(result.charge_residual))
    throw std::range_error("nonfinite Donnan state");
  for (auto [m,z] : bulk.ions()) {
    const double c = m ? bulk.medium().solvent_density*m*std::exp(-z*y) : 0.;
    if (!std::isfinite(c)) throw std::range_error("nonfinite confined concentration");
    result.concentrations.push_back(c);
  }
  return result;
}

inline Slit slit(const Electrolyte& bulk, double width, const Boundary& left, const Boundary& right,
                 SlitOptions options = {}) {
  using namespace confinement_detail;
  const Problem p(bulk,width,left,right);
  const auto n = options.intervals;
  if (n<2 || n%2 || n >= std::vector<Fluid>().max_size() || options.max_iterations == 0 ||
      !(options.tolerance > 0 && options.tolerance < 1 && p.length/n > 0 && std::isfinite(n/p.length)))
    throw std::invalid_argument("invalid slit grid or iteration controls");
  const double a = pinned(left) ? left.value/p.vt : 0.;
  const double b = pinned(right) ? right.value/p.vt : 0.;
  Vector y(n+1);
  for (std::size_t i=0; i<=n; ++i) y[i] = std::lerp(a,b,double(i)/n);
  for (std::size_t iteration = 0; ; ++iteration) {
    const Equations eq(p,y);
    const auto correction = eq.solve(eq.residual);
    auto norm = [&](const Vector& change) {
      double maximum = 0;
      for (std::size_t i=0; i<=n; ++i) {
        if (!std::isfinite(change[i])) throw std::range_error("nonfinite slit correction");
        maximum = std::max(maximum,std::abs(change[i])/(1+std::abs(y[i])));
      }
      return maximum;
    };
    const double size = norm(correction);
    if (size <= options.tolerance) return report(p,y,iteration,width);
    if (iteration == options.max_iterations) throw std::runtime_error("slit Newton iteration limit");
    bool accepted = false;
    Vector trial(y.size());
    for (double scale = 1; scale > 1e-12; scale *= .5) {
      for (std::size_t i=0; i<=n; ++i) trial[i] = y[i]-scale*correction[i];
      try {
        const Equations next(p,trial);
        // Use the same inverse Jacobian for both residuals. This measures
        // progress in potential units even when fine-grid flux differences
        // have reached their local rounding floor.
        if (norm(eq.solve(next.residual)) < (1-1e-4*scale)*size) {
          y.swap(trial);
          accepted = true;
          break;
        }
      } catch (const std::range_error&) {
        // Retry with a shorter step if a trial crosses the exponential range.
      }
    }
    if (!accepted) throw std::runtime_error("slit residual did not decrease");
  }
}
} // namespace chemistry::solutions::surface
