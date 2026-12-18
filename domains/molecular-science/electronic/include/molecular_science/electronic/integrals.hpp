// Nonrelativistic all-electron molecular integrals, atomic units throughout.
// McMurchie & Davidson (1978), Hermite expansion for Cartesian s and p functions.
#pragma once

#include <calx/linalg/dense.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::electronic {

using calx::linalg::Matrix;
using Point = std::array<double, 3>;
inline constexpr double bohr_nm = 0.0529177210544;

struct Nucleus {
  int z;
  Point position;  // bohr
};
inline Nucleus nucleus_nm(int z, Point nm) {
  for (double& x : nm) x /= bohr_nm;
  return {z, nm};
}

enum class Orbital { s, px, py, pz };
struct Primitive {
  double exponent, coefficient;  // bohr^-2 and coefficient of a normalized primitive
};
struct Gaussian {
  std::size_t atom;  // index in the list of nuclei
  Orbital orbital;
  std::vector<Primitive> terms;
};

namespace detail {

inline Point difference(const Point& a, const Point& b) {
  return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}
inline double squared(const Point& a) { return a[0]*a[0] + a[1]*a[1] + a[2]*a[2]; }
inline std::array<int,3> powers(Orbital l) {
  return {l == Orbital::px, l == Orbital::py, l == Orbital::pz};
}
inline double primitive_norm(double alpha, Orbital l) {
  return std::pow(2 * alpha / std::numbers::pi, 0.75) * (l == Orbital::s ? 1 : 2 * std::sqrt(alpha));
}

// Rescale the contraction once. Retain coefficients on normalized primitives.
inline void normalize(Gaussian& f, std::size_t atoms) {
  if (f.atom >= atoms || f.orbital < Orbital::s || f.orbital > Orbital::pz || f.terms.empty())
    throw std::invalid_argument("integrals: invalid basis centre, orbital or contraction");
  for (auto [a,c] : f.terms)
    if (!(a > 0 && std::isfinite(a) && std::isfinite(c)))
      throw std::invalid_argument("integrals: invalid primitive");
  double norm2 = 0;
  for (auto [a,c] : f.terms)
    for (auto [b,d] : f.terms)
      norm2 += c * d * std::pow(2 * std::sqrt(a*b) / (a+b), f.orbital == Orbital::s ? 1.5 : 2.5);
  if (!(norm2 > 0 && std::isfinite(norm2))) throw std::invalid_argument("integrals: zero or unresolved contraction");
  for (auto& t : f.terms) t.coefficient /= std::sqrt(norm2);
}

// Pair product along one axis. Strip exp[-ab(A-B)^2/(a+b)] before
// expanding in derivatives with respect to the Gaussian product centre P.
// The kinetic operator can raise one power by two, hence degree four.
inline std::array<double,5> hermite(int i, int j, double pa, double pb, double inv2p) {
  std::array<double,5> e{1};
  for (int l = 0; l < i+j; ++l) {
    const double x = l < i ? pa : pb;
    auto prev = e;
    for (int t = 0; t <= l+1; ++t) {
      e[t] = x * prev[t];
      if (t) e[t] += inv2p * prev[t-1];
      if (t < l) e[t] += (t+1) * prev[t+1];
    }
  }
  return e;
}

struct Term {
  int x, y, z;
  double coefficient;
};
struct Pair {
  double exponent;
  Point centre;
  std::array<Term,4> terms; // s-s, s-p, p-p parallel or p-p perpendicular
  int count = 0;
};

// R^n_000 = (-2p)^n F_n(T). Only n <= 4 occurs for s,p quartets.
// Use the positive exp(-T) expansion at n=4 and downward recurrence for
// small T. Upward recurrence from erf is well conditioned at larger T.
struct Coulomb {
  Point d;
  std::array<double,5> base{};
  Coulomb(double p, Point delta) : d(delta) {
    const double t = p * squared(d), e = std::exp(-t);
    if (!(t >= 0 && std::isfinite(t))) throw std::domain_error("integrals: Coulomb argument outside range");
    if (t < 8) {
      double term = e / 9;
      base[4] = term;
      for (int k = 1; k <= 80; ++k) {
        term *= t / (4.5 + k);
        base[4] += term;
        if (term <= std::numeric_limits<double>::epsilon() * base[4]) break;
      }
      for (int n = 3; n >= 0; --n) base[n] = (2*t*base[n+1] + e) / (2*n+1);
    } else {
      base[0] = 0.5 * std::sqrt(std::numbers::pi/t) * std::erf(std::sqrt(t));
      for (int n = 0; n < 4; ++n) base[n+1] = ((2*n+1)*base[n] - e) / (2*t);
    }
    double scale = 1;
    for (auto& v : base) { v *= scale; scale *= -2*p; }
  }
  double at(int x, int y, int z, int n = 0) const {
    if (x) return d[0]*at(x-1,y,z,n+1) + (x > 1 ? (x-1)*at(x-2,y,z,n+1) : 0);
    if (y) return d[1]*at(x,y-1,z,n+1) + (y > 1 ? (y-1)*at(x,y-2,z,n+1) : 0);
    if (z) return d[2]*at(x,y,z-1,n+1) + (z > 1 ? (z-1)*at(x,y,z-2,n+1) : 0);
    return base.at(static_cast<std::size_t>(n));
  }
};

struct OneElectron {
  double overlap = 0, kinetic = 0, attraction = 0;
  Point position{};
};

inline std::vector<Pair> expand(const Gaussian& f, const Gaussian& g, const std::vector<Nucleus>& atoms, OneElectron& h) {
  constexpr double pi = std::numbers::pi;
  const auto i = powers(f.orbital), j = powers(g.orbital);
  const auto A = atoms[f.atom].position, B = atoms[g.atom].position, ab = difference(A,B);
  std::vector<Pair> out;
  for (auto [a,c] : f.terms) for (auto [b,d] : g.terms) {
    const double p = a+b;
    const double w = c*d * primitive_norm(a, f.orbital) * primitive_norm(b, g.orbital)
                     * std::exp(-a*b/p * squared(ab));
    if (w == 0) continue;
    Pair pair{};
    pair.exponent = p;
    std::array<std::array<double,5>,3> e;
    Point raised;
    for (int k = 0; k < 3; ++k) {
      const double pa = -b/p*ab[k], pb = a/p*ab[k];
      pair.centre[k] = A[k] + pa;
      e[k] = hermite(i[k], j[k], pa, pb, 0.5/p);
      raised[k] = hermite(i[k], j[k]+2, pa, pb, 0.5/p)[0];
    }
    const double volume = w * std::pow(pi/p, 1.5);
    const double s = volume * e[0][0] * e[1][0] * e[2][0];
    h.overlap += s;
    // -1/2 Laplacian on g. All powers of g are at most one, so the
    // j(j-1) term vanishes. The first Hermite derivative has first moment one.
    for (int k = 0; k < 3; ++k) {
      const double other = volume * e[(k+1)%3][0] * e[(k+2)%3][0];
      h.kinetic += b*(2*j[k]+1)*s - 2*b*b*raised[k]*other;
      h.position[k] += pair.centre[k]*s + e[k][1]*other;
    }
    for (int x = 0; x <= i[0]+j[0]; ++x)
      for (int y = 0; y <= i[1]+j[1]; ++y)
        for (int z = 0; z <= i[2]+j[2]; ++z) {
          const double coeff = w * e[0][x] * e[1][y] * e[2][z];
          if (coeff != 0) pair.terms[pair.count++] = {x,y,z,coeff};
        }
    for (const auto& nucleus : atoms) {
      const Coulomb r(p, difference(pair.centre, nucleus.position));
      double sum = 0;
      for (int k = 0; k < pair.count; ++k) {
        const auto [x,y,z,q] = pair.terms[k];
        sum += q * r.at(x,y,z);
      }
      h.attraction -= (2*pi/p) * nucleus.z * sum;
    }
    out.push_back(pair);
  }
  return out;
}

inline double repulsion(const std::vector<Pair>& ab, const std::vector<Pair>& cd) {
  constexpr double pi = std::numbers::pi;
  double value = 0;
  for (const auto& a : ab) for (const auto& b : cd) {
    const double p = a.exponent, q = b.exponent;
    const Coulomb r(p*q/(p+q), difference(a.centre,b.centre));
    double sum = 0;
    for (int u = 0; u < a.count; ++u) for (int v = 0; v < b.count; ++v) {
      const auto [i,j,k,left] = a.terms[u];
      const auto [x,y,z,right] = b.terms[v];
      // Derivatives with respect to the second centre act on P-Q.
      sum += left * ((x+y+z)%2 ? -right : right) * r.at(i+x,j+y,k+z);
    }
    value += sum / (p*q*std::sqrt(p+q));
  }
  return 2 * pi*pi * std::sqrt(pi) * value;
}

inline std::size_t pair_index(std::size_t a, std::size_t b) {
  if (a < b) std::swap(a,b);
  return a*(a+1)/2+b;
}
inline std::size_t triangular(std::size_t n) {
  if (n && (n == std::numeric_limits<std::size_t>::max() || n > std::numeric_limits<std::size_t>::max()/(n+1)))
    throw std::length_error("integrals: pair storage overflow");
  return n*(n+1)/2;
}
}  // namespace detail

struct Integrals {
  std::vector<Nucleus> atoms;
  std::vector<Gaussian> basis;
  std::size_t electrons;
  double nuclear_repulsion;
  Matrix overlap, kinetic, attraction;
  std::array<Matrix,3> position;  // <mu|r|nu>
  std::vector<double> packed;     // eightfold permutation symmetry

  // Chemists' notation (ij|kl). i,j refer to electron 1 and k,l to electron 2.
  double eri(std::size_t i, std::size_t j, std::size_t k, std::size_t l) const {
    if (std::max({i,j,k,l}) >= basis.size()) throw std::out_of_range("integrals: invalid basis index");
    using detail::pair_index;
    return packed[pair_index(pair_index(i,j), pair_index(k,l))];
  }
};

inline Integrals build_integrals(std::vector<Nucleus> atoms, std::vector<Gaussian> basis, int charge = 0) {
  if (atoms.empty() || basis.empty()) throw std::invalid_argument("integrals: empty molecule or basis");
  double nuclear = 0;
  long long electrons = -static_cast<long long>(charge);
  for (std::size_t i = 0; i < atoms.size(); ++i) {
    if (atoms[i].z <= 0 || !std::isfinite(detail::squared(atoms[i].position)))
      throw std::invalid_argument("integrals: invalid nucleus");
    electrons += atoms[i].z;
    for (std::size_t j = 0; j < i; ++j) {
      const double d = std::sqrt(detail::squared(detail::difference(atoms[i].position,atoms[j].position)));
      if (!(d > 0 && std::isfinite(d))) throw std::invalid_argument("integrals: coincident or unresolved nuclei");
      nuclear += static_cast<double>(atoms[i].z) * atoms[j].z / d;
    }
  }
  if (electrons < 0) throw std::invalid_argument("integrals: negative electron count");
  for (auto& orbital : basis) detail::normalize(orbital, atoms.size());
  const auto n = basis.size(), pairs = detail::triangular(n), total = detail::triangular(pairs);
  Integrals out{std::move(atoms), std::move(basis), static_cast<std::size_t>(electrons), nuclear,
                Matrix(n), Matrix(n), Matrix(n), {Matrix(n), Matrix(n), Matrix(n)}, std::vector<double>(total)};
  std::vector<std::vector<detail::Pair>> products;
  products.reserve(pairs);
  for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j <= i; ++j) {
    detail::OneElectron h;
    products.push_back(detail::expand(out.basis[i], out.basis[j], out.atoms, h));
    out.overlap(i,j) = out.overlap(j,i) = h.overlap;
    out.kinetic(i,j) = out.kinetic(j,i) = h.kinetic;
    out.attraction(i,j) = out.attraction(j,i) = h.attraction;
    for (int k = 0; k < 3; ++k) out.position[k](i,j) = out.position[k](j,i) = h.position[k];
  }
  for (std::size_t a = 0; a < pairs; ++a)
    for (std::size_t b = 0; b <= a; ++b)
      out.packed[detail::pair_index(a,b)] = detail::repulsion(products[a],products[b]);
  return out;
}

// STO-3G H-Ne. Use the rounded EMSL table distributed with PySCF, sto-3g.dat.
// AO order per atom: 1s, then 2s, 2px, 2py, 2pz where present.
inline Integrals sto3g(std::vector<Nucleus> atoms, int charge = 0) {
  using Triple = std::array<double,3>;
  static constexpr Triple core[] = {
    {3.42525091,0.62391373,0.16885540}, {6.36242139,1.15892300,0.31364979},
    {16.1195750,2.9362007,0.7946505}, {30.1678710,5.4951153,1.4871927},
    {48.7911130,8.8873622,2.4052670}, {71.6168370,13.0450960,3.5305122},
    {99.1061690,18.0523120,4.8856602}, {130.7093200,23.8088610,6.4436083},
    {166.6791300,30.3608120,8.2168207}, {207.0156100,37.7081510,10.2052970}};
  static constexpr Triple outer[] = {
    {0.6362897,0.1478601,0.0480887}, {1.3148331,0.3055389,0.0993707},
    {2.2369561,0.5198205,0.1690618}, {2.9412494,0.6834831,0.2222899},
    {3.7804559,0.8784966,0.2857144}, {5.0331513,1.1695961,0.3803890},
    {6.4648032,1.5022812,0.4885885}, {8.2463151,1.9162662,0.6232293}};
  std::vector<Gaussian> basis;
  for (std::size_t i = 0; i < atoms.size(); ++i) {
    const int z = atoms[i].z;
    if (z < 1 || z > 10) throw std::invalid_argument("sto3g: only H through Ne tabulated");
    const auto shell = [&](Orbital l, Triple a, Triple c) {
      basis.push_back({i,l,{{a[0],c[0]}, {a[1],c[1]}, {a[2],c[2]}}});
    };
    shell(Orbital::s, core[z-1], {0.15432897,0.53532814,0.44463454});
    if (z > 2) {
      shell(Orbital::s, outer[z-3], {-0.09996723,0.39951283,0.70011547});
      for (const auto l : {Orbital::px,Orbital::py,Orbital::pz})
        shell(l, outer[z-3], {0.15591627,0.60768372,0.39195739});
    }
  }
  return build_integrals(std::move(atoms), std::move(basis), charge);
}

}  // namespace molecular_science::electronic
