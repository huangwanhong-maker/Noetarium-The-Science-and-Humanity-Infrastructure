// Analytic nuclear derivatives of stationary unrestricted Hartree-Fock energies.
// Differentiate the basis functions and the nuclear operators explicitly.
// The energy-weighted overlap term accounts for the moving AO metric.
#pragma once

#include <molecular_science/open_shell/uhf.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

namespace molecular_science::open_shell {
namespace detail {

// Differentiating a p-p product can produce a d-p product. A quartet then
// requires Hermite Coulomb derivatives of order five. Reuse the electronic
// integral engine through order four and extend just the leading derivative.
class GradientCoulomb {
 public:
  GradientCoulomb(double p, Point d) : base_(p,d) {
    const double t = p*ed::squared(d), e = std::exp(-t);
    const double scale = -2*p, fourth = scale*scale*scale*scale;
    if (t >= 8) {
      fifth_ = scale*(9*base_.base[4]-fourth*e)/(2*t);
    } else {
      double term = e/11, sum = term;
      for (int k = 1; k <= 80; ++k) {
        term *= t/(5.5+k);
        sum += term;
        if (term <= std::numeric_limits<double>::epsilon()*sum) break;
      }
      fifth_ = scale*fourth*sum;
    }
  }

  double at(int x, int y, int z) const {
    if (x+y+z <= 4) return base_.at(x,y,z);
    // Follow only the order-five branch of the Hermite recurrence.
    // Each contraction of a pair of indices returns to order four.
    int n = 0;
    double value = 0, product = 1;
    while (x > 0) {
      --x; ++n;
      if (x) value += product*x*base_.at(x-1,y,z,n);
      product *= base_.d[0];
    }
    while (y > 0) {
      --y; ++n;
      if (y) value += product*y*base_.at(0,y-1,z,n);
      product *= base_.d[1];
    }
    while (z > 0) {
      --z; ++n;
      if (z) value += product*z*base_.at(0,0,z-1,n);
      product *= base_.d[2];
    }
    return value + product*fifth_;
  }

 private:
  ed::Coulomb base_;
  double fifth_;
};

struct DerivativeTerms {
  std::array<ed::Term,12> terms{};
  std::size_t count = 0;
};
struct DifferentiatedPair {
  double exponent;
  Point centre;
  std::array<DerivativeTerms,3> derivative{};
};

// d/dA [(x-A)^i exp(-a(x-A)^2)] = 2a g_(i+1) - i g_(i-1).
// Retain the normalization of the original function in both terms.
// The kinetic energy operator acts on the unmodified second function.
inline std::vector<DifferentiatedPair> differentiate(const Integrals& mol, std::size_t mu, std::size_t nu,
                                                     double density, double weighted, std::vector<Point>& gradient) {
  constexpr double pi = std::numbers::pi;
  const auto& f = mol.basis[mu];
  const auto& g = mol.basis[nu];
  const auto i = ed::powers(f.orbital), j = ed::powers(g.orbital);
  const auto A = mol.atoms[f.atom].position, B = mol.atoms[g.atom].position;
  const auto ab = ed::difference(A,B);
  std::vector<DifferentiatedPair> out;
  for (auto [a,c] : f.terms) for (auto [b,d] : g.terms) {
    const double p = a+b;
    const double w = c*d*ed::primitive_norm(a,f.orbital)*ed::primitive_norm(b,g.orbital)
                     *std::exp(-a*b/p*ed::squared(ab));
    if (w == 0) continue;
    DifferentiatedPair pair{p,{}};
    for (int k = 0; k < 3; ++k) pair.centre[k] = A[k]-b/p*ab[k];
    for (int axis = 0; axis < 3; ++axis) {
      auto& deriv = pair.derivative[axis];
      for (int change : {1,-1}) {
        if (change == -1 && i[axis] == 0) continue;
        auto m = i;
        m[axis] += change;
        const double prefactor = w*(change == 1 ? 2*a : -i[axis]);
        std::array<std::array<double,5>,3> e;
        Point raised{};
        for (int k = 0; k < 3; ++k) {
          const double pa = -b/p*ab[k], pb = a/p*ab[k];
          e[k] = ed::hermite(m[k],j[k],pa,pb,0.5/p);
          // Only the zeroth Hermite coefficient of the product with
          // j+2 powers is needed. This avoids constructing degree five.
          const auto h = ed::hermite(m[k],j[k]+1,pa,pb,0.5/p);
          raised[k] = pb*h[0]+h[1];
        }
        if (f.atom != g.atom) {
          const double volume = prefactor*std::pow(pi/p,1.5);
          const double ds = volume*e[0][0]*e[1][0]*e[2][0];
          double dt = 0;
          for (int k = 0; k < 3; ++k) {
            const double other = volume*e[(k+1)%3][0]*e[(k+2)%3][0];
            dt += b*(2*j[k]+1)*ds - 2*b*b*raised[k]*other;
          }
          gradient[f.atom][axis] += 2*(density*dt-weighted*ds);
        }
        for (int x = 0; x <= m[0]+j[0]; ++x)
          for (int y = 0; y <= m[1]+j[1]; ++y)
            for (int z = 0; z <= m[2]+j[2]; ++z) {
              const double value = prefactor*e[0][x]*e[1][y]*e[2][z];
              if (value != 0) deriv.terms[deriv.count++] = {x,y,z,value};
            }
      }
    }
    // Translation invariance supplies the derivative of the nuclear
    // attraction operator from the two derivatives of its AO arguments.
    for (std::size_t atom = 0; atom < mol.atoms.size(); ++atom) {
      if (atom == f.atom) continue;
      const auto& nucleus = mol.atoms[atom];
      const ed::Coulomb r(p,ed::difference(pair.centre,nucleus.position));
      for (int axis = 0; axis < 3; ++axis) {
        const auto& deriv = pair.derivative[axis];
        double sum = 0;
        for (std::size_t k = 0; k < deriv.count; ++k) {
          const auto [x,y,z,value] = deriv.terms[k];
          sum += value*r.at(x,y,z);
        }
        const double dv = -4*pi/p*nucleus.z*density*sum;
        gradient[f.atom][axis] += dv;
        gradient[atom][axis] -= dv;
      }
    }
    out.push_back(pair);
  }
  return out;
}

inline Point repulsion_derivative(const std::vector<DifferentiatedPair>& first, const std::vector<ed::Pair>& second) {
  constexpr double pi = std::numbers::pi;
  Point value{};
  for (const auto& a : first) for (const auto& b : second) {
    const double p = a.exponent, q = b.exponent;
    const GradientCoulomb r(p*q/(p+q),ed::difference(a.centre,b.centre));
    const double scale = 2*pi*pi*std::sqrt(pi)/(p*q*std::sqrt(p+q));
    for (int axis = 0; axis < 3; ++axis) {
      const auto& terms = a.derivative[axis];
      double sum = 0;
      for (std::size_t u = 0; u < terms.count; ++u) for (int v = 0; v < b.count; ++v) {
        const auto [i,j,k,left] = terms.terms[u];
        const auto [x,y,z,right] = b.terms[v];
        sum += left*((x+y+z)%2 ? -right : right)*r.at(i+x,j+y,k+z);
      }
      value[axis] += scale*sum;
    }
  }
  return value;
}

} // namespace detail

// dE/dR in hartree/bohr, one vector per nucleus. Supply the stationary
// UHF solution at this exact geometry. No MP2 response is included.
inline std::vector<Point> gradient(const Integrals& mol, const Unrestricted& hf) {
  namespace ed = electronic::detail;
  detail::validate(mol,hf);
  const auto n = mol.basis.size();
  std::vector<Point> result(mol.atoms.size());
  if (result.size() == 1) return result;
  for (std::size_t i = 0; i < mol.atoms.size(); ++i)
    for (std::size_t j = 0; j < i; ++j) {
      const auto d = ed::difference(mol.atoms[i].position,mol.atoms[j].position);
      const double scale = -static_cast<double>(mol.atoms[i].z)*mol.atoms[j].z/std::pow(ed::squared(d),1.5);
      for (int k = 0; k < 3; ++k) {
        result[i][k] += scale*d[k];
        result[j][k] -= scale*d[k];
      }
    }
  const auto density = hf.alpha.density+hf.beta.density;
  Matrix weighted(n);
  for (const auto* spin : {&hf.alpha,&hf.beta}) {
    const auto& c = spin->coefficients;
    for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j < n; ++j)
      for (std::size_t o = 0; o < spin->occupied; ++o) weighted(i,j) += c(i,o)*c(j,o)*spin->orbital_energies[o];
  }
  std::vector<std::vector<ed::Pair>> products;
  products.reserve(ed::triangular(n));
  for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j <= i; ++j) {
    ed::OneElectron ignored;
    products.push_back(ed::expand(mol.basis[i],mol.basis[j],mol.atoms,ignored));
  }
  // Sum over ordered (i,j), differentiating only i. The four equivalent
  // placements of the differentiated orbital cancel the 1/2 and give 2.
  for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j < n; ++j) {
    const auto first = detail::differentiate(mol,i,j,density(i,j),weighted(i,j),result);
    const auto atom = mol.basis[i].atom;
    for (std::size_t k = 0; k < n; ++k) for (std::size_t l = 0; l <= k; ++l) {
      if (mol.basis[j].atom == atom && mol.basis[k].atom == atom && mol.basis[l].atom == atom) continue;
      double weight = (k == l ? 1 : 2)*density(i,j)*density(k,l);
      for (const auto* p : {&hf.alpha.density,&hf.beta.density}) {
        weight -= (*p)(i,k)*(*p)(j,l);
        if (k != l) weight -= (*p)(i,l)*(*p)(j,k);
      }
      if (weight == 0) continue;
      const auto v = detail::repulsion_derivative(first,products[ed::pair_index(k,l)]);
      for (int axis = 0; axis < 3; ++axis) result[atom][axis] += 2*weight*v[axis];
    }
  }
  return result;
}

} // namespace molecular_science::open_shell
