// Adiabatic electronic energies as an isolated-molecule geometry callback.
// Geometry inputs in nm, energy in kJ/mol, forces in kJ/(mol nm).
#pragma once

#include <molecular_science/dft/kohn_sham.hpp>
#include <molecular_science/geometry/geometry.hpp>

#include <cmath>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace molecular_science::quantum_dynamics {

enum class Method { rhf, mp2, ci, rks };

struct Options {
  double step_nm = 5e-5;
  int order = 4;  // centred second or fourth order
  electronic::ScfOptions scf{100,1e-12,1e-11};
  dft::GridOptions grid{};
  dft::Correlation correlation = dft::Correlation::pw92_modified;
  std::size_t frozen = 0;  // MP2 only
};

class BornOppenheimer {
 public:
  explicit BornOppenheimer(std::vector<int> elements, Method method = Method::rhf, int charge = 0, Options options = {})
      : elements_(std::move(elements)), method_(method), charge_(charge), options_(options) {
    if (elements_.empty() || !(options.step_nm > 0 && std::isfinite(options.step_nm)) ||
        (options.order != 2 && options.order != 4))
      throw std::invalid_argument("BornOppenheimer: invalid atom count or difference stencil");
    long long electrons = -static_cast<long long>(charge);
    std::size_t orbitals = 0;
    for (int z : elements_) {
      if (z < 1 || z > 10) throw std::invalid_argument("BornOppenheimer: STO-3G supports H through Ne");
      electrons += z;
      orbitals += z <= 2 ? 1 : 5;
    }
    if (method < Method::rhf || method > Method::rks || electrons <= 0 || electrons%2 ||
        static_cast<std::size_t>(electrons/2) > orbitals || (method == Method::ci && electrons != 2) ||
        (method != Method::mp2 && options.frozen) || options.frozen > static_cast<std::size_t>(electrons/2))
      throw std::invalid_argument("BornOppenheimer: incompatible method or electron count");
  }

  double hartree(std::span<const geometry::Vec3> x) const { return solve(relative(x)).energy; }
  double energy(std::span<const geometry::Vec3> x) const { return geometry::hartree_kj_mol * hartree(x); }

  geometry::Evaluation operator()(std::span<const geometry::Vec3> x) const {
    auto p = relative(x);
    const auto centre = solve(p);
    geometry::Evaluation out{geometry::hartree_kj_mol*centre.energy,geometry::Positions(p.size()),0};
    // The isolated one-centre energy is exactly translation invariant.
    if (p.size() > 1) {
      for (std::size_t i = 0; i < p.size(); ++i) {
        for (std::size_t k = 0; k < 3; ++k) {
          const double original = p[i][k];
          const auto derivative = [&](double h) {
            const double plus = original+h, minus = original-h;
            if (!(plus > original && minus < original && std::isfinite(plus-minus)))
              throw std::domain_error("BornOppenheimer: unresolved finite-difference displacement");
            p[i][k] = plus;
            const double high = displaced(p,centre.density,i,k,h);
            p[i][k] = minus;
            const double low = displaced(p,centre.density,i,k,-h);
            p[i][k] = original;
            return (high-low)/(plus-minus);
          };
          const double small = derivative(options_.step_nm);
          const double slope = options_.order == 2 ? small : (4*small-derivative(2*options_.step_nm))/3;
          out.forces[i][k] = -geometry::hartree_kj_mol*slope;
        }
        out.virial += dot(p[i],out.forces[i]);
      }
    }
    geometry::check(out,x.size());
    return out;
  }

 private:
  struct Solution {
    double energy;
    electronic::Matrix density;
  };
  std::vector<int> elements_;
  Method method_;
  int charge_;
  Options options_;

  geometry::Positions relative(std::span<const geometry::Vec3> x) const {
    if (x.size() != elements_.size()) throw std::invalid_argument("BornOppenheimer: atom count mismatch");
    geometry::Positions result;
    result.reserve(x.size());
    for (auto v : x) {
      const auto r = v - x.front();
      if (!geometry::finite(r)) throw std::invalid_argument("BornOppenheimer: invalid coordinates");
      result.push_back(r);
    }
    return result;
  }

  // Rebuild all basis integrals and any molecular grid. The centre density
  // initializes each displaced SCF independently. No history crosses calls.
  Solution solve(const geometry::Positions& p, electronic::Matrix initial = {}) const {
    static_assert(electronic::bohr_nm == geometry::bohr_nm);
    std::vector<electronic::Nucleus> atoms;
    atoms.reserve(p.size());
    for (std::size_t i = 0; i < p.size(); ++i)
      atoms.push_back(electronic::nucleus_nm(elements_[i],{p[i].x,p[i].y,p[i].z}));
    const auto mol = electronic::sto3g(std::move(atoms),charge_);
    Solution result{};
    if (method_ == Method::ci) {
      result.energy = electronic::two_electron_ci(mol);
    } else if (method_ == Method::rks) {
      auto ks = dft::rks(mol,options_.grid,options_.correlation,options_.scf,std::move(initial));
      result = {ks.energy,std::move(ks.density)};
    } else {
      auto hf = electronic::rhf(mol,options_.scf,std::move(initial));
      const double correction = method_ == Method::mp2 ? electronic::mp2(mol,hf,options_.frozen) : 0;
      result = {hf.energy+correction,std::move(hf.density)};
    }
    if (!std::isfinite(result.energy)) throw std::domain_error("BornOppenheimer: nonfinite energy");
    return result;
  }
  double displaced(const geometry::Positions& p, const electronic::Matrix& initial,
                   std::size_t i, std::size_t k, double h) const {
    try {
      return solve(p,initial).energy;
    } catch (const std::runtime_error& e) {
      throw std::runtime_error("BornOppenheimer: atom "+std::to_string(i)+" displaced "+
                               (h > 0 ? "+" : "-")+"xyz"[k]+" failed: "+e.what());
    }
  }
};

}  // namespace molecular_science::quantum_dynamics
