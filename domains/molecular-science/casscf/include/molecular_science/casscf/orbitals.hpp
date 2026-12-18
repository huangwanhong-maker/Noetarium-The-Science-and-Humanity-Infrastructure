// Small-space complete active space SCF. Exact CI at every displaced
// orbital frame, analytic first derivatives and a numerical relaxed Hessian.
#pragma once
#include <molecular_science/casscf/reduced.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::casscf {

struct Options {
  std::vector<double> weights{1}; // lowest states in energy order, normalized internally
  std::size_t max_determinants = 512, max_iterations = 30;
  double gradient_tolerance = 1e-7;      // Euclidean orbital gradient norm
  double curvature_tolerance = 1e-5;     // accepted magnitude of small negative curvature
  double difference_step = 2e-4;
  double initial_radius = .2, maximum_radius = .6;
};

struct Rotation {
  std::size_t i, j; // positive step sends column i toward column j
};

struct Evaluation {
  double energy;                 // weighted total energy, hartree
  std::vector<double> gradient;
  Solution ci;
};

struct Iteration {
  double energy, gradient_norm, minimum_curvature, radius;
};

struct Result {
  Matrix coefficients;           // optimized orbital columns in the original AO basis
  Evaluation optimized;
  std::vector<Iteration> history; // accepted orbital frames, including the initial and final
  std::size_t evaluations;       // includes displaced and rejected CI calculations
};

namespace detail {
inline double norm(const std::vector<double>& v) {
  double result = 0;
  for (auto x : v) result = std::hypot(result,x);
  return result;
}

inline Densities average(const Space& space, const Solution& sol, const std::vector<double>& weights) {
  const auto m = space.active.size();
  Densities out{Matrix(m),std::vector<double>(m*m*m*m)};
  for (std::size_t i=0; i<weights.size(); ++i) {
    const auto d = density_matrices(space,sol,i);
    for (std::size_t j=0; j<d.one.a.size(); ++j) out.one.a[j] += weights[i]*d.one.a[j];
    for (std::size_t j=0; j<d.two.size(); ++j) out.two[j] += weights[i]*d.two[j];
  }
  return out;
}

// Restore inactive closed shells. The cross terms are direct products
// minus half-exchange products because the core occupies both spins.
inline Matrix orbital_derivative(const electronic::OrbitalBasis& mo, const Space& space,
                                 const Densities& active, double expected) {
  const auto n = mo.size(), m = space.active.size();
  auto occupied = space.core;
  occupied.insert(occupied.end(),space.active.begin(),space.active.end());
  std::vector<std::size_t> index(n,m);
  Matrix d(n), a(n);
  for (auto p : space.core) d(p,p) = 2;
  for (std::size_t i=0; i<m; ++i) {
    index[space.active[i]] = i;
    for (std::size_t j=0; j<m; ++j) a(space.active[i],space.active[j]) = active.one(i,j);
  }
  const auto gamma = a+d;
  const auto product = [&](auto p, auto q, auto r, auto s) {
    return d(p,q)*gamma(r,s)+a(p,q)*d(r,s);
  };
  Matrix g(n);
  double energy = mo.nuclear_repulsion();
  for (auto p : occupied) for (auto q : occupied) {
    energy += mo.core()(p,q)*gamma(p,q);
    for (std::size_t t=0; t<n; ++t) g(t,p) += 2*mo.core()(t,q)*gamma(p,q);
    for (auto r : occupied) for (auto s : occupied) {
      double tensor = product(p,q,r,s)-.5*product(p,s,r,q);
      if (index[p] < m && index[q] < m && index[r] < m && index[s] < m)
        tensor += active.gamma(index[p],index[q],index[r],index[s]);
      if (tensor == 0) continue;
      energy += .5*mo.eri(p,q,r,s)*tensor;
      for (std::size_t t=0; t<n; ++t) g(t,p) += 2*mo.eri(t,q,r,s)*tensor;
    }
  }
  if (!(std::abs(energy-expected) < 1e-9*(1+std::abs(expected))))
    throw std::runtime_error("CASSCF: density and CI energies disagree");
  electronic::detail::largest(g);
  return g;
}

// Minimize the quadratic model in a Euclidean ball. In the Hessian
// eigenbasis, find the shift by bisection. In the hard case, use the
// remaining radius in a direction of most negative curvature.
inline std::vector<double> trust_step(const calx::linalg::SymmetricEigen& h,
                                     const std::vector<double>& gradient, double radius) {
  const auto n = gradient.size();
  const auto& u = h.vectors;
  std::vector<double> z(n), p(n);
  for (std::size_t i=0; i<n; ++i) for (std::size_t j=0; j<n; ++j) z[i] += u(j,i)*gradient[j];
  const auto fill = [&](double shift) {
    for (std::size_t i=0; i<n; ++i) p[i] = -z[i]/(h.values[i]+shift);
    return norm(p);
  };
  const double minimum = h.values.front();
  double lower = std::max(0.,1e-12*(1+std::abs(minimum))-minimum);
  if (fill(lower) > radius) {
    double upper = lower+norm(gradient)/radius;
    for (int k=0; k<70; ++k) {
      const double mid = std::midpoint(lower,upper);
      if (fill(mid) > radius) lower = mid;
      else upper = mid;
    }
    fill(upper);
  } else if (minimum < 0) {
    double slack = radius*radius;
    for (std::size_t j=1; j<n; ++j) slack -= p[j]*p[j];
    p[0] = -std::copysign(std::sqrt(std::max(0.,slack)),z[0]);
  }
  std::vector<double> step(n);
  for (std::size_t i=0; i<n; ++i) for (std::size_t j=0; j<n; ++j) step[i] += u(i,j)*p[j];
  return step;
}
} // namespace detail

class Optimizer {
 public:
  Optimizer(electronic::Integrals mol, Space space, Options opt = {})
      : mol_(std::move(mol)), space_(std::move(space)), options_(std::move(opt)) {
    const auto n = mol_.basis.size();
    if (!n || space_.active.empty() || space_.active.size() > 32 ||
        space_.alpha > space_.active.size() || space_.beta > space_.active.size() ||
        space_.core.size() > mol_.electrons/2 ||
        2*space_.core.size()+space_.alpha+space_.beta != mol_.electrons)
      throw std::invalid_argument("CASSCF: invalid orbital or electron count");
    auto& o = options_;
    if (!o.max_determinants || !o.max_iterations || o.weights.empty() ||
        !(o.initial_radius > 0 && o.maximum_radius >= o.initial_radius && o.maximum_radius <= 1.5 &&
          o.gradient_tolerance > 0 && std::isfinite(o.gradient_tolerance) &&
          o.curvature_tolerance >= 0 && std::isfinite(o.curvature_tolerance) &&
          o.difference_step >= 1e-7 && o.difference_step <= .01))
      throw std::invalid_argument("CASSCF: invalid optimization settings");
    double sum = 0;
    for (std::size_t i=0; i<o.weights.size(); ++i) {
      if (!(o.weights[i] > 0 && (!i || o.weights[i] <= o.weights[i-1])))
        throw std::invalid_argument("CASSCF: weights must be positive and nonincreasing");
      sum += o.weights[i];
    }
    if (!std::isfinite(sum)) throw std::invalid_argument("CASSCF: nonfinite state weights");
    for (auto& w : o.weights) w /= sum;
    std::vector<int> block(n,0);
    for (auto p : space_.core) {
      if (p >= n || block[p]) throw std::invalid_argument("CASSCF: invalid or repeated inactive orbital");
      block[p] = 1;
    }
    for (auto p : space_.active) {
      if (p >= n || block[p]) throw std::invalid_argument("CASSCF: invalid or repeated active orbital");
      block[p] = 2;
    }
    for (std::size_t i=0; i<n; ++i) for (std::size_t j=i+1; j<n; ++j)
      if (block[i] != block[j]) rotations_.push_back({i,j});
  }

  const std::vector<Rotation>& rotations() const { return rotations_; }
  const Space& space() const { return space_; }
  const std::vector<double>& weights() const { return options_.weights; }

  Matrix rotate(const Matrix& c, const std::vector<double>& step) const {
    if (c.n != mol_.basis.size() || c.a.size() != c.n*c.n || step.size() != rotations_.size())
      throw std::invalid_argument("CASSCF: invalid frame or rotation dimension");
    Matrix skew(c.n);
    for (std::size_t a=0; a<step.size(); ++a) {
      const auto [i,j] = rotations_[a];
      if (!std::isfinite(step[a])) throw std::invalid_argument("CASSCF: nonfinite rotation");
      skew(j,i) = .5*step[a];
      skew(i,j) = -skew(j,i);
    }
    // Orthogonal Cayley transform, matching exp(K) through second order.
    const auto identity = Matrix::identity(c.n);
    auto out = c*calx::linalg::solve(identity-skew,identity+skew);
    electronic::detail::largest(out);
    return out;
  }

  Evaluation evaluate(const Matrix& c) const {
    const electronic::OrbitalBasis mo(mol_,c);
    const multireference::Hamiltonian h(mo,space_);
    auto ci = h.full(options_.weights.size(),options_.max_determinants);
    double energy = 0;
    for (std::size_t i=0; i<ci.states.size(); ++i) energy += options_.weights[i]*ci.states[i].energy;
    const auto rdm = detail::average(space_,ci,options_.weights);
    const auto g = detail::orbital_derivative(mo,space_,rdm,energy);
    std::vector<double> gradient;
    for (auto [i,j] : rotations_) gradient.push_back(g(j,i)-g(i,j));
    return {energy,std::move(gradient),std::move(ci)};
  }

  Result optimize(Matrix c) const {
    const auto n = rotations_.size();
    const auto& opt = options_;
    std::vector<Iteration> history;
    auto point = evaluate(c);
    std::size_t calls = 1;
    double radius = opt.initial_radius;
    for (;;) {
      Matrix h(n);
      // Re-solve CI on both sides of each displacement. This includes
      // the change of CI amplitudes in the orbital curvature.
      for (std::size_t j=0; j<n; ++j) {
        std::vector<double> step(n);
        step[j] = opt.difference_step;
        auto plus = evaluate(rotate(c,step));
        step[j] = -opt.difference_step;
        auto minus = evaluate(rotate(c,step));
        calls += 2;
        for (std::size_t i=0; i<n; ++i)
          h(i,j) = (plus.gradient[i]-minus.gradient[i])/(2*opt.difference_step);
      }
      // The symmetric part removes the frame commutator away from
      // stationarity, giving the Hessian of the scalar local model.
      h = .5*(h+electronic::detail::transpose(h));
      electronic::detail::largest(h);
      const auto eig = calx::linalg::symmetric_eigen(h);
      const auto grad_norm = detail::norm(point.gradient);
      const auto lowest = n ? eig.values.front() : 0.;
      history.push_back({point.energy,grad_norm,lowest,radius});
      if (grad_norm <= opt.gradient_tolerance && lowest >= -opt.curvature_tolerance)
        return {std::move(c),std::move(point),std::move(history),calls};
      if (history.size() > opt.max_iterations) throw std::runtime_error("CASSCF: orbital iteration limit exceeded");
      bool accepted = false;
      for (int trial=0; trial<12 && !accepted; ++trial) {
        const auto d = detail::trust_step(eig,point.gradient,radius);
        double predicted = 0;
        for (std::size_t i=0; i<n; ++i) {
          predicted -= point.gradient[i]*d[i];
          for (std::size_t j=0; j<n; ++j) predicted -= .5*h(i,j)*d[i]*d[j];
        }
        if (!(predicted > 0 && std::isfinite(predicted)))
          throw std::runtime_error("CASSCF: unresolved trust-region model");
        auto frame = rotate(c,d);
        auto next = evaluate(frame);
        ++calls;
        const auto gain = point.energy-next.energy;
        const auto ratio = gain/predicted;
        const auto noise = 128*std::numeric_limits<double>::epsilon()*(1+std::abs(point.energy));
        if (ratio > .1 || (predicted <= noise && gain >= -noise && detail::norm(next.gradient) < .5*grad_norm)) {
          accepted = true;
          point = std::move(next);
          c = std::move(frame);
        }
        if (ratio < .25) radius *= .25;
        else if (ratio > .75 && detail::norm(d) > .8*radius) radius = std::min(opt.maximum_radius,2*radius);
      }
      if (!accepted) throw std::runtime_error("CASSCF: no reliable orbital step");
    }
  }

 private:
  electronic::Integrals mol_;
  Space space_;
  Options options_;
  std::vector<Rotation> rotations_;
};

} // namespace molecular_science::casscf
