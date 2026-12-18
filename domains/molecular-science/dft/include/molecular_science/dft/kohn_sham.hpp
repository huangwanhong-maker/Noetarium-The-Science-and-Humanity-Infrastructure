// Spin-unpolarized local-density Kohn-Sham equations. Atomic units throughout.
#pragma once

#include <molecular_science/electronic/hartree_fock.hpp>
#include <calx/quadrature/gauss.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::dft {

using electronic::Integrals;
using electronic::Matrix;
using electronic::Point;

enum class Correlation { pw92_modified, pz81, none };
struct Local {
  double energy;     // exchange-correlation energy per electron, hartree
  double potential;  // derivative of rho * energy with respect to rho
};

// Dirac exchange plus a uniform-electron-gas correlation energy. Use
// v_c = eps_c - (r_s/3) d eps_c / d r_s for the spin-summed density.
inline Local lda(double rho, Correlation choice = Correlation::pw92_modified) {
  if (!(rho >= 0 && std::isfinite(rho))) throw std::invalid_argument("lda: invalid density");
  if (rho == 0) return {};
  constexpr double pi = std::numbers::pi;
  const double root = std::cbrt(rho), r = std::cbrt(3/(4*pi))/root, u = std::sqrt(r);
  const double vx = -std::cbrt(3/pi)*root;
  double ec = 0, scaled_derivative = 0;
  switch (choice) {
    case Correlation::pw92_modified: {
      // PW92 with the more precise leading coefficient used by Libxc LDA_C_PW_MOD.
      constexpr double a = 0.0310907, alpha = 0.21370;
      constexpr double b1 = 7.5957, b2 = 3.5876, b3 = 1.6382, b4 = 0.49294;
      const double q = 2*a*(b1*u+b2*r+b3*r*u+b4*r*r);
      const double rq = 2*a*(0.5*b1*u+b2*r+1.5*b3*r*u+2*b4*r*r);
      const double log = std::log1p(1/q);
      ec = -2*a*(1+alpha*r)*log;
      scaled_derivative = -2*a*(alpha*r*log - (1+alpha*r)*(rq/q)/(1+q));
      break;
    }
    case Correlation::pz81:
      if (r < 1) {
        const double log = std::log(r);
        ec = 0.0311*log - 0.048 + 0.002*r*log - 0.0116*r;
        scaled_derivative = 0.0311 + 0.002*r*(log+1) - 0.0116*r;
      } else {
        const double q = 1 + 1.0529*u + 0.3334*r;
        ec = -0.1423/q;
        scaled_derivative = -ec*(0.5*1.0529*u+0.3334*r)/q;
      }
      break;
    case Correlation::none: break;
    default: throw std::invalid_argument("lda: unknown functional");
  }
  return {0.75*vx + ec,vx + ec - scaled_derivative/3};
}

struct GridOptions {
  std::size_t radial = 56, polar = 20, azimuth = 40;
  double scale = 1;  // bohr, r = scale * (1+x)/(1-x)
};

struct XcIntegral {
  double energy, electrons;
  Matrix potential;
};

// Equal-radius Becke partition, three iterations of the cubic switch.
// Independent grids share the same molecular density in every iteration.
class MolecularGrid {
 public:
  explicit MolecularGrid(const Integrals& mol, GridOptions grid = {}) : n_(mol.basis.size()) {
    if (grid.radial < 2 || grid.polar < 2 || grid.azimuth < 3 || !(grid.scale > 0 && std::isfinite(grid.scale)))
      throw std::invalid_argument("MolecularGrid: invalid grid");
    const auto m = mol.atoms.size();
    Matrix distance(m);
    for (std::size_t i = 0; i < m; ++i)
      for (std::size_t j = 0; j < i; ++j)
        distance(i,j) = length(mol.atoms[i].position,mol.atoms[j].position);
    std::vector<double> radii(m), cells(m);
    const auto radial = calx::quadrature::gauss_legendre(grid.radial);
    const auto polar = calx::quadrature::gauss_legendre(grid.polar);
    const double step = 2*std::numbers::pi/grid.azimuth;
    for (std::size_t a = 0; a < m; ++a) {
      const auto& centre = mol.atoms[a].position;
      for (std::size_t j = 0; j < grid.radial; ++j) {
        const double x = radial.x[j], r = grid.scale*(1+x)/(1-x);
        const double w = radial.w[j] * r*r * 2*grid.scale/((1-x)*(1-x));
        for (std::size_t k = 0; k < grid.polar; ++k) {
          const double u = polar.x[k], s = r * std::sqrt(1-u*u);
          for (std::size_t l = 0; l < grid.azimuth; ++l) {
            const double phi = (l+0.5)*step;
            const Point p{centre[0]+s*std::cos(phi),centre[1]+s*std::sin(phi),centre[2]+r*u};
            std::fill(cells.begin(),cells.end(),1.0);
            for (std::size_t i = 0; i < m; ++i) {
              radii[i] = length(p,mol.atoms[i].position);
              for (std::size_t b = 0; b < i; ++b) {
                double t = std::clamp((radii[i]-radii[b])/distance(i,b),-1.,1.);
                for (int it = 0; it < 3; ++it) t *= 1.5 - 0.5*t*t;
                cells[i] *= 0.5*(1-t);
                cells[b] *= 0.5*(1+t);
              }
            }
            const double sum = std::accumulate(cells.begin(),cells.end(),0.);
            if (!(sum > 0)) throw std::domain_error("MolecularGrid: unresolved partition");
            if (cells[a] == 0) continue;
            const auto chi = electronic::atomic_orbitals(mol,p);
            if (std::all_of(chi.begin(),chi.end(),[](double v){return v == 0;})) continue;
            weight_.push_back(w*polar.w[k]*step*cells[a]/sum);
            basis_.insert(basis_.end(),chi.begin(),chi.end());
          }
        }
      }
    }
  }
  std::size_t size() const { return weight_.size(); }

  // Evaluate the functional and its derivative on exactly the same grid.
  XcIntegral integrate(const Matrix& density, Correlation choice = Correlation::pw92_modified) const {
    if (density.n != n_) throw std::invalid_argument("MolecularGrid: density size mismatch");
    XcIntegral out{0,0,Matrix(n_)};
    for (std::size_t k = 0; k < size(); ++k) {
      const double* chi = basis_.data()+n_*k;
      double rho = 0;
      for (std::size_t i = 0; i < n_; ++i) {
        double row = 0;
        for (std::size_t j = 0; j < n_; ++j) row += density(i,j)*chi[j];
        rho += chi[i]*row;
      }
      if (!(rho >= -1e-13)) throw std::domain_error("MolecularGrid: negative or nonfinite density");
      if (rho <= 0) continue;
      const auto xc = lda(rho,choice);
      out.electrons += weight_[k]*rho;
      out.energy += weight_[k]*rho*xc.energy;
      for (std::size_t i = 0; i < n_; ++i) {
        const double factor = weight_[k]*xc.potential*chi[i];
        for (std::size_t j = 0; j <= i; ++j) out.potential(i,j) += factor*chi[j];
      }
    }
    for (std::size_t i = 0; i < n_; ++i)
      for (std::size_t j = 0; j < i; ++j) out.potential(j,i) = out.potential(i,j);
    return out;
  }

 private:
  static double length(const Point& a, const Point& b) {
    return std::sqrt(electronic::detail::squared(electronic::detail::difference(a,b)));
  }
  std::size_t n_;
  std::vector<double> weight_, basis_;
};

struct KohnSham : electronic::ClosedShell {
  double hartree_energy, xc_energy, grid_electrons;
  std::size_t points;
};

inline KohnSham rks(const Integrals& mol, GridOptions grid = {}, Correlation correlation = Correlation::pw92_modified,
                    electronic::ScfOptions options = {}, Matrix initial = {}) {
  const MolecularGrid quadrature(mol,grid);
  const auto n = mol.basis.size();
  double hartree = 0, exc = 0, electrons = 0;
  auto build = [&](const Matrix& core, const Matrix& d) {
    const auto xc = quadrature.integrate(d,correlation);
    Matrix coulomb(n);
    for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j <= i; ++j) {
      double value = 0;
      for (std::size_t k = 0; k < n; ++k)
        for (std::size_t l = 0; l < n; ++l) value += d(k,l)*mol.eri(i,j,k,l);
      coulomb(i,j) = coulomb(j,i) = value;
    }
    hartree = 0.5*electronic::detail::inner(d,coulomb);
    exc = xc.energy;
    electrons = xc.electrons;
    const double energy = mol.nuclear_repulsion + electronic::detail::inner(d,core) + hartree + exc;
    return electronic::detail::MeanField{core+coulomb+xc.potential,energy};
  };
  auto solution = electronic::detail::closed_shell(mol,options,std::move(initial),build);
  return {std::move(solution),hartree,exc,electrons,quadrature.size()};
}

}  // namespace molecular_science::dft
