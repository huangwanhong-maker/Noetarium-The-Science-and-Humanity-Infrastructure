// Small-signal Poisson-Nernst-Planck response about a stationary Channel.
// Harmonics use exp(+i*omega*t), with a left-minus-right voltage drive.
#pragma once
#include <chemistry/solutions/transport.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace chemistry::solutions::transport {

enum class Contact { blocking, reservoir };
using Complex = std::complex<double>;
using Phasors = std::vector<Complex>;

struct Response {
  double frequency;                       // Hz
  Contact left, right;
  Complex admittance, impedance;           // S/m^2 and ohm m^2
  Complex apparent_capacitance;            // admittance/(i omega) in F/m^2
  std::array<Complex,2> charge;             // plate charge per volt, F/m^2
  Phasors potential;                       // local V per V of drive
  std::vector<Phasors> concentrations;      // mol/(m^3 V) at nodes
  std::vector<Phasors> flux;                // mol/(m^2 s V) at faces
  Phasors ionic, displacement, total;       // current response in S/m^2
  double stationarity_defect;              // largest scaled DC flux mismatch
  double current_defect;                   // largest AC total-current deviation, S/m^2
};

namespace impedance_detail {
inline Complex finite(Complex z) {
  if (!std::isfinite(z.real()) || !std::isfinite(z.imag()))
    throw std::range_error("nonfinite PNP harmonic");
  return z;
}

inline double angular(double hz) {
  const double omega = 2*std::numbers::pi*hz;
  if (!(omega>0 && std::isfinite(omega))) throw std::invalid_argument("expected positive finite frequency");
  return omega;
}

// Interleave the real and imaginary parts at each scalar degree of freedom.
struct System {
  calx::linalg::Band matrix;
  Vector rhs;

  System(std::size_t order, std::size_t width) {
    const auto limit = Vector().max_size();
    if (width>(limit-4)/6 || order>limit/2/(6*width+4)) throw std::length_error("impedance grid too large");
    matrix = calx::linalg::Band(2*order,2*width+1,2*width+1);
    rhs.resize(2*order);
  }
  void add(std::size_t row, std::size_t col, Complex z) {
    finite(z);
    matrix(2*row,2*col) += z.real();
    matrix(2*row+1,2*col+1) += z.real();
    if (z.imag()!=0) {
      matrix(2*row+1,2*col) += z.imag();
      matrix(2*row,2*col+1) -= z.imag();
    }
  }
  Phasors solve() {
    const auto values = calx::linalg::band_solve(calx::linalg::band_lu(std::move(matrix)),rhs);
    Phasors result(values.size()/2);
    for (std::size_t i=0; i<result.size(); ++i) result[i] = finite({values[2*i],values[2*i+1]});
    return result;
  }
};

inline double dc_check(const Channel& cell, Contact left, Contact right) {
  const auto& state = cell.state();
  const auto n = cell.intervals();
  double worst = 0;
  for (std::size_t k=0; k<cell.species().size(); ++k) {
    const auto& c = state.concentrations[k];
    const auto z = cell.species()[k].charge;
    double previous = 0, scale = 0;
    for (std::size_t j=0; j<n; ++j) {
      const double x = z*(state.potential[j+1]-state.potential[j])/cell.thermal_voltage();
      const auto f = detail::fitted(c[j],c[j+1],x);
      const double weight = std::max({c[j],c[j+1],std::abs(f.value)});
      if (j || left==Contact::blocking)
        worst = std::max(worst,detail::checked(std::abs(previous-f.value)/std::max(scale,weight)));
      previous = f.value;
      scale = weight;
    }
    if (right==Contact::blocking) worst = std::max(worst,detail::checked(std::abs(previous)/scale));
  }
  return worst;
}
} // namespace impedance_detail

// Dirichlet perturbation +1/2 and -1/2 V as a normalization of derivatives.
// Reservoir concentrations are clamped. At a blocking port the ionic
// current of each species vanishes, while displacement current can flow.
inline Response impedance(const Channel& cell, double hz, Contact left = Contact::blocking,
                          Contact right = Contact::blocking, double stationarity_tolerance = 1e-9) {
  using namespace impedance_detail;
  auto valid = [](Contact c) { return c==Contact::blocking || c==Contact::reservoir; };
  if (!valid(left) || !valid(right) || !(stationarity_tolerance>0 && stationarity_tolerance<1))
    throw std::invalid_argument("invalid impedance controls");
  const Complex iw{0,angular(hz)};
  const auto& state = cell.state();
  const auto& species = cell.species();
  const auto n = cell.intervals(), count = species.size();
  const auto index = [&](std::size_t j) { return j*(count+1); };
  const auto weight = [&](std::size_t j) { return j==0 || j==n ? .5 : 1.; };
  const auto clamped = [&](std::size_t j) {
    return (j==0 && left==Contact::reservoir) || (j==n && right==Contact::reservoir);
  };
  const double dx = cell.spacing(), vt = cell.thermal_voltage(), eps = cell.permittivity();
  const bool closed = left==Contact::blocking && right==Contact::blocking;
  const double defect = dc_check(cell,left,right);
  if (defect>stationarity_tolerance)
    throw std::domain_error("PNP operating point is not stationary for the selected contacts");
  System system(index(n+1),2*count+1);
  system.add(0,0,1.);
  system.add(index(n),index(n),1.);
  system.rhs.front() = .5/vt;
  system.rhs[2*index(n)] = -.5/vt;

  // With two blocking ends represent cumulative concentration in each
  // species by b_j = sum_{l<j} w_l dc_l, b_0 = b_{n+1} = 0. This
  // enforces inventory exactly and removes the zero-frequency null mode.
  auto add_dc = [&](std::size_t row, std::size_t j, std::size_t k, double scale) {
    if (closed) {
      if (j) system.add(row,index(j)+k+1,-scale/weight(j));
      if (j<n) system.add(row,index(j+1)+k+1,scale/weight(j));
    } else if (!clamped(j)) system.add(row,index(j)+k+1,scale);
  };
  for (std::size_t j=1; j<n; ++j) {
    const auto i = index(j);
    system.add(i,i,2.);
    system.add(i,index(j-1),-1.);
    system.add(i,index(j+1),-1.);
    for (std::size_t k=0; k<count; ++k) add_dc(i,j,k,-faraday*species[k].charge*dx*dx/(eps*vt));
  }
  for (std::size_t k=0; k<count; ++k) {
    const auto [z,d] = species[k];
    const auto& c = state.concentrations[k];
    const auto frequency = iw*(dx*dx/d);
    for (std::size_t j=0; j<=n; ++j) {
      const auto row = index(j)+k+1;
      if (clamped(j) || (closed && j==0)) system.add(row,row,1.);
      else system.add(row,row,closed ? frequency : frequency*weight(j));
    }
    for (std::size_t j=0; j<n; ++j) {
      const double x = z*(state.potential[j+1]-state.potential[j])/vt;
      const auto f = detail::fitted(c[j],c[j+1],x);
      auto add_flux = [&](std::size_t row, double sign) {
        add_dc(row,j,k,sign*f.left);
        add_dc(row,j+1,k,sign*f.right);
        system.add(row,index(j),-sign*z*f.derivative);
        system.add(row,index(j+1),sign*z*f.derivative);
      };
      if (closed) add_flux(index(j+1)+k+1,1.);
      else {
        if (!clamped(j)) add_flux(index(j)+k+1,1.);
        if (!clamped(j+1)) add_flux(index(j+1)+k+1,-1.);
      }
    }
  }
  const auto solution = system.solve();
  Response out{};
  out.frequency = hz;
  out.left = left;
  out.right = right;
  out.stationarity_defect = defect;
  out.potential.resize(n+1);
  for (std::size_t j=0; j<=n; ++j) out.potential[j] = finite(vt*solution[index(j)]);
  out.concentrations.assign(count,Phasors(n+1));
  out.flux.assign(count,Phasors(n+2));
  out.ionic.resize(n+2);
  out.displacement.resize(n+2);
  out.total.resize(n+2);
  Phasors displacement(n+2);
  for (std::size_t j=1; j<=n; ++j)
    displacement[j] = eps/dx*(out.potential[j-1]-out.potential[j]);
  displacement[0] = displacement[1];
  displacement[n+1] = displacement[n];
  for (std::size_t k=0; k<count; ++k) {
    const auto [z,d] = species[k];
    auto& dc = out.concentrations[k];
    auto& flux = out.flux[k];
    auto value = [&](std::size_t j) { return j<=n ? solution[index(j)+k+1] : Complex{}; };
    for (std::size_t j=0; j<=n; ++j)
      dc[j] = finite(closed ? (value(j+1)-(j ? value(j) : Complex{}))/weight(j) : value(j));
    if (closed) {
      for (std::size_t j=1; j<=n; ++j) flux[j] = -iw*dx*value(j);
    } else if (left==Contact::blocking) {
      for (std::size_t j=0; j<=n; ++j) flux[j+1] = flux[j]-iw*(dx*weight(j))*dc[j];
    } else if (right==Contact::blocking) {
      for (std::size_t j=n+1; j-- > 0;) flux[j] = flux[j+1]+iw*(dx*weight(j))*dc[j];
    } else {
      const auto& c = state.concentrations[k];
      for (std::size_t j=0; j<n; ++j) {
        const double x = z*(state.potential[j+1]-state.potential[j])/vt;
        const auto f = detail::fitted(c[j],c[j+1],x);
        flux[j+1] = (d/dx)*(f.left*dc[j]+f.right*dc[j+1]
                          + z*f.derivative*(solution[index(j+1)]-solution[index(j)]));
      }
      flux.front() = flux[1];
      flux.back() = flux[n];
    }
    for (std::size_t j=0; j<n+2; ++j) out.ionic[j] += faraday*z*finite(flux[j]);
    displacement[0] -= .5*dx*faraday*z*dc[0];
    displacement[n+1] += .5*dx*faraday*z*dc[n];
  }
  out.charge = {displacement[0],-displacement[n+1]};
  for (std::size_t j=0; j<n+2; ++j) {
    out.displacement[j] = finite(iw*displacement[j]);
    out.total[j] = finite(out.displacement[j]+out.ionic[j]);
  }
  out.admittance = out.total[0];
  out.impedance = finite(1./out.admittance);
  out.apparent_capacitance = finite(out.admittance/iw);
  for (auto j : out.total)
    out.current_defect = std::max(out.current_defect,detail::checked(std::abs(j-out.admittance)));
  return out;
}

// Exact continuum Debye-Falkenhagen response for a uniform, unbiased,
// equal-diffusivity electrolyte between ideally blocking plates.
inline Complex blocking_impedance(const surface::Electrolyte& bulk, double length, double diffusion, double hz) {
  if (!(length>0 && diffusion>0 && std::isfinite(length) && std::isfinite(diffusion)))
    throw std::invalid_argument("invalid blocking cell");
  const Complex iw{0,impedance_detail::angular(hz)};
  const auto kappa = 1/bulk.debye_length();
  const Complex k = std::sqrt(kappa*kappa+iw/diffusion);
  const auto a = k*(.5*length);
  const Complex ratio = a.real()>30 ? Complex{1.} : std::tanh(a);
  return impedance_detail::finite(2.*(kappa*kappa*ratio+(iw/diffusion)*a)/(iw*bulk.permittivity()*k*k*k));
}

// Optional area-specific series resistance and ideal compact capacitances.
// With blocking ports the same terminal current flows through both layers.
inline Complex terminal_impedance(const Response& response, double resistance,
                                  double left_capacitance, double right_capacitance) {
  if (response.left!=Contact::blocking || response.right!=Contact::blocking ||
      !(resistance>=0 && std::isfinite(resistance) && left_capacitance>0 && right_capacitance>0))
    throw std::invalid_argument("series compact layers require blocking contacts and physical parameters");
  const Complex iw{0,impedance_detail::angular(response.frequency)};
  return impedance_detail::finite(response.impedance+resistance+(1/left_capacitance+1/right_capacitance)/iw);
}
} // namespace chemistry::solutions::transport
