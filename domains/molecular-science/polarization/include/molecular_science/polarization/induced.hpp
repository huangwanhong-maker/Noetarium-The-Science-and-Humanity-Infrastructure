// Variational induced dipoles in vacuum. Positions in nm, charges in e,
// polarizabilities in nm^3, induced dipoles in e nm. No periodic images.
#pragma once

#include <molecular_science/mechanics/ewald.hpp>
#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/eigen.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::polarization {

using geometry::Vec3;
using geometry::Positions;

struct Site {
  double charge;
  double polarizability;    // zero gives a nonpolarizable charge
  double thole = 0.39;
};

enum class Coupling { direct, mutual };
struct Options {
  Coupling coupling = Coupling::mutual;
  bool include_charge_pairs = true;
  bool damping = true;
  Vec3 external{};  // uniform field in e/nm^2, before multiplication by Coulomb constant
  double stability_floor = 1e-9;
};

struct Response {
  geometry::Evaluation state;
  Positions induced;
  Vec3 dipole;  // total, including the permanent charges about the input origin
  calx::linalg::Matrix polarizability; // molecular susceptibility, 3 by 3 in nm^3
  double permanent, induction; // kJ/mol
  double minimum_eigenvalue, condition, relative_residual;
};

namespace detail {
struct Tensor {
  double g, h, k; // g, -g'/r, -h'/r, including exponential damping
};

inline Tensor coupling(double r, const Site& a, const Site& b, bool damp) {
  const double inv = 1/r, inv2 = inv*inv;
  double l3 = 1, l5 = 1, l7 = 1;
  if (damp && a.polarizability > 0 && b.polarizability > 0) {
    const double t = std::min(a.thole,b.thole)*(r*r*r)/(std::sqrt(a.polarizability)*std::sqrt(b.polarizability));
    if (std::isnan(t)) throw std::range_error("polarization: unresolved damping argument");
    if (t < 50) {
      const double e = std::exp(-t);
      l3 = -std::expm1(-t);
      // lambda5 starts at t^2/2. Sum its small-t series without cancellation.
      if (t < 0.05) {
        double term = 0.5*t*t;
        l5 = term;
        for (int n = 2; n < 12; ++n) {
          term *= -t*n/((n-1.)*(n+1.));
          l5 += term;
        }
      } else l5 = l3-t*e;
      l7 = l5-0.6*t*t*e;
    }
  }
  const double cube = inv*inv2;
  Tensor out{l3*cube,3*l5*cube*inv2,15*l7*cube*inv2*inv2};
  if (!std::isfinite(out.g) || !std::isfinite(out.h) || !std::isfinite(out.k))
    throw std::range_error("polarization: unrepresentable interaction tensor");
  return out;
}

struct Pair {
  std::size_t i,j;
  Vec3 r;
  Tensor tensor;
};
} // namespace detail

class InducedDipoles {
 public:
  explicit InducedDipoles(std::vector<Site> sites, Options options = {})
      : sites_(std::move(sites)), options_(options) {
    if (sites_.empty() || !finite(options.external) ||
        (options.coupling != Coupling::direct && options.coupling != Coupling::mutual) ||
        !(options.stability_floor > 0 && options.stability_floor < 1))
      throw std::invalid_argument("polarization: invalid field, options or empty molecule");
    if (sites_.size() > std::vector<double>().max_size()/9/sites_.size())
      throw std::length_error("polarization: induction matrix too large");
    for (auto a : sites_) {
      if (!(std::isfinite(a.charge) && a.polarizability >= 0 && std::isfinite(a.polarizability) &&
            a.thole > 0 && std::isfinite(a.thole)))
        throw std::invalid_argument("polarization: invalid site");
      root_.push_back(std::sqrt(a.polarizability));
    }
  }

  geometry::Evaluation operator()(std::span<const Vec3> x) const { return solve(x).state; }

  Response solve(std::span<const Vec3> x) const {
    const auto n = sites_.size();
    if (x.size() != n || !std::all_of(x.begin(),x.end(),geometry::finite))
      throw std::invalid_argument("polarization: invalid coordinates or site count");
    using calx::linalg::Matrix;
    constexpr double c = mechanics::coulomb_constant;
    const bool mutual = options_.coupling == Coupling::mutual;
    const auto ext = options_.external;
    Response result{{0,Positions(n),0},Positions(n),{},Matrix(3),0,0,1,1,0};
    auto& forces = result.state.forces;
    auto& mu = result.induced;
    auto a = Matrix::identity(3*n);
    Positions field(n,ext);
    std::vector<detail::Pair> pairs;
    for (std::size_t i = 0; i < n; ++i) {
      const double qi = sites_[i].charge;
      result.dipole += qi*x[i];
      result.permanent -= c*qi*dot(x[i],ext);
      forces[i] += (c*qi)*ext;
      result.state.virial += dot(x[i],forces[i]);
      for (std::size_t j = 0; j < i; ++j) {
        const auto r = x[i]-x[j];
        const double distance = norm(r);
        if (!(distance > 0 && std::isfinite(distance))) throw std::domain_error("polarization: unresolved pair distance");
        const auto tensor = detail::coupling(distance,sites_[i],sites_[j],options_.damping);
        pairs.push_back({i,j,r,tensor});
        const double qj = sites_[j].charge;
        field[i] += (qj*tensor.g)*r;
        field[j] -= (qi*tensor.g)*r;
        if (options_.include_charge_pairs) {
          const double energy = c*qi*qj/distance;
          const auto force = (energy/(distance*distance))*r;
          forces[i] += force;
          forces[j] -= force;
          result.state.virial += energy;
          result.permanent += energy;
        }
        // Scaled variables u_i = mu_i / sqrt(alpha_i). Inactive sites
        // decouple as identity rows and contribute zero induced moment.
        if (mutual) for (int k = 0; k < 3; ++k) for (int l = 0; l < 3; ++l) {
          const double t = tensor.h*r[k]*r[l]-(k == l ? tensor.g : 0.);
          const double element = -root_[i]*root_[j]*t;
          if (!std::isfinite(element)) throw std::range_error("polarization: nonfinite interaction");
          a(3*i+k,3*j+l) = a(3*j+l,3*i+k) = element;
        }
      }
    }

    const auto eigenvalues = calx::linalg::symmetric_eigen(a).values;
    result.minimum_eigenvalue = eigenvalues.front();
    if (!(result.minimum_eigenvalue > options_.stability_floor && std::isfinite(eigenvalues.back())))
      throw std::domain_error("polarization: induction matrix unstable or too close to singularity");
    result.condition = eigenvalues.back()/eigenvalues.front();
    if (!std::isfinite(result.condition)) throw std::range_error("polarization: unresolved condition number");
    const auto factor = calx::linalg::cholesky(a);
    if (!factor.positive_definite) throw std::domain_error("polarization: nonpositive induction curvature");
    std::vector<double> rhs(3*n);
    for (std::size_t i = 0; i < n; ++i) for (int k = 0; k < 3; ++k) rhs[3*i+k] = root_[i]*field[i][k];
    const auto u = calx::linalg::cholesky_solve(factor,rhs);
    double residual = 0, scale = 0;
    for (std::size_t i = 0; i < 3*n; ++i) {
      double r = -rhs[i];
      for (std::size_t j = 0; j < 3*n; ++j) r += a(i,j)*u[j];
      scale = std::hypot(scale,rhs[i]);
      residual = std::hypot(residual,r);
    }
    result.relative_residual = scale ? residual/scale : residual;
    if (!(result.relative_residual < 1e-8)) throw std::runtime_error("polarization: unresolved induced dipoles");
    for (std::size_t i = 0; i < n; ++i) {
      for (int k = 0; k < 3; ++k) mu[i][k] = root_[i]*u[3*i+k];
      result.dipole += mu[i];
      result.induction -= 0.5*c*dot(mu[i],field[i]);
    }
    // The same factorization yields the derivative of total dipole with
    // respect to a uniform probing field along each laboratory axis.
    for (int axis = 0; axis < 3; ++axis) {
      std::fill(rhs.begin(),rhs.end(),0.);
      for (std::size_t i = 0; i < n; ++i) rhs[3*i+axis] = root_[i];
      auto response = calx::linalg::cholesky_solve(factor,rhs);
      for (std::size_t i = 0; i < n; ++i) for (int k = 0; k < 3; ++k)
        result.polarizability(k,axis) += root_[i]*response[3*i+k];
    }
    // Differentiate the full variational energy at fixed mu. The derivative
    // of the optimized mu drops out because its first variation vanishes.
    for (const auto& [i,j,r,tensor] : pairs) {
      const auto [g,h,k] = tensor;
      const auto d = sites_[j].charge*mu[i]-sites_[i].charge*mu[j];
      auto force = g*d-h*dot(d,r)*r;
      if (mutual) {
        const double left = dot(mu[i],r), right = dot(mu[j],r);
        force += h*(dot(mu[i],mu[j])*r+left*mu[j]+right*mu[i])-k*left*right*r;
      }
      force *= c;
      forces[i] += force;
      forces[j] -= force;
      result.state.virial += dot(r,force);
    }
    result.state.energy = result.permanent+result.induction;
    geometry::check(result.state,n);
    if (!finite(result.dipole) || !std::all_of(mu.begin(),mu.end(),geometry::finite))
      throw std::range_error("polarization: nonfinite dipoles");
    for (auto v : result.polarizability.a)
      if (!std::isfinite(v)) throw std::range_error("polarization: nonfinite response");
    return result;
  }

 private:
  std::vector<Site> sites_;
  Options options_;
  std::vector<double> root_;
};

} // namespace molecular_science::polarization
