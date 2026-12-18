// Collinear unrestricted Born-Oppenheimer surface for isolated molecules.
// Geometry coordinates in nm, energies in kJ/mol, forces in kJ/(mol nm).
#pragma once

#include <molecular_science/open_shell/gradient.hpp>
#include <molecular_science/geometry/geometry.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace molecular_science::open_shell {

class Surface {
 public:
  explicit Surface(std::vector<int> elements, int spin, int charge = 0, bool use_mp2 = false, Options options = {})
      : elements_(std::move(elements)), spin_(spin), charge_(charge), mp2_(use_mp2), options_(options) {
    long long electrons = -static_cast<long long>(charge);
    std::size_t orbitals = 0;
    for (int z : elements_) {
      if (z < 1 || z > 10) throw std::invalid_argument("Surface: STO-3G supports H through Ne");
      electrons += z;
      orbitals += z <= 2 ? 1 : 5;
    }
    if (elements_.empty() || electrons <= 0) throw std::invalid_argument("Surface: invalid atom or electron count");
    const auto [na,nb] = detail::occupations(static_cast<std::size_t>(electrons),orbitals,spin);
    if ((options.mixing_angle != 0 && (spin || na == orbitals)) ||
        (!mp2_ && options.frozen) || options.frozen > std::min(na,nb) ||
        (mp2_ && !(options.step_nm > 0 && std::isfinite(options.step_nm))))
      throw std::invalid_argument("Surface: incompatible starting guess, frozen core or difference step");
  }

  // Uncorrected UHF diagnostics, including the dipole about the input origin.
  Unrestricted solve(std::span<const geometry::Vec3> x) const {
    const auto p = relative(x);
    auto hf = uhf(integrals(p),spin_,options_);
    for (int k = 0; k < 3; ++k) hf.dipole[k] += charge_*(x.front()[k]/geometry::bohr_nm);
    return hf;
  }
  double hartree(std::span<const geometry::Vec3> x) const {
    const auto mol = integrals(relative(x));
    return total(mol,uhf(mol,spin_,options_));
  }
  double energy(std::span<const geometry::Vec3> x) const { return geometry::hartree_kj_mol*hartree(x); }

  geometry::Evaluation operator()(std::span<const geometry::Vec3> x) const {
    auto p = relative(x);
    const auto mol = integrals(p);
    const auto hf = uhf(mol,spin_,options_);
    geometry::Evaluation out{geometry::hartree_kj_mol*total(mol,hf),geometry::Positions(p.size()),0};
    if (!mp2_) {
      const auto g = gradient(mol,hf);
      for (std::size_t i = 0; i < p.size(); ++i)
        for (int k = 0; k < 3; ++k)
          out.forces[i][k] = -(geometry::hartree_kj_mol/geometry::bohr_nm)*g[i][k];
    } else if (p.size() > 1) {
      // UMP2 is nonvariational. Re-converge the HF reference at each
      // displacement, using the same central densities as the starting guess.
      const SpinDensity start{hf.alpha.density,hf.beta.density};
      for (std::size_t i = 0; i < p.size(); ++i) for (int k = 0; k < 3; ++k) {
        const double original = p[i][k];
        const auto slope = [&](double h) {
          const double plus = original+h, minus = original-h;
          if (!(plus > original && minus < original && std::isfinite(plus-minus)))
            throw std::domain_error("Surface: unresolved displacement");
          p[i][k] = plus;
          const double high = displaced(p,start,i,k,h);
          p[i][k] = minus;
          const double low = displaced(p,start,i,k,-h);
          p[i][k] = original;
          return (high-low)/(plus-minus);
        };
        const double small = slope(options_.step_nm);
        const double large = slope(2*options_.step_nm);
        out.forces[i][k] = -geometry::hartree_kj_mol*(4*small-large)/3;
      }
    }
    for (std::size_t i = 0; i < p.size(); ++i) out.virial += dot(p[i],out.forces[i]);
    geometry::check(out,x.size());
    return out;
  }

 private:
  std::vector<int> elements_;
  int spin_, charge_;
  bool mp2_;
  Options options_;

  geometry::Positions relative(std::span<const geometry::Vec3> x) const {
    if (x.size() != elements_.size()) throw std::invalid_argument("Surface: atom count mismatch");
    geometry::Positions p;
    p.reserve(x.size());
    for (auto v : x) {
      const auto r = v - x.front();
      if (!geometry::finite(r)) throw std::invalid_argument("Surface: invalid coordinates");
      p.push_back(r);
    }
    return p;
  }

  Integrals integrals(const geometry::Positions& p) const {
    static_assert(electronic::bohr_nm == geometry::bohr_nm);
    std::vector<electronic::Nucleus> atoms;
    atoms.reserve(p.size());
    for (std::size_t i = 0; i < p.size(); ++i)
      atoms.push_back(electronic::nucleus_nm(elements_[i],{p[i].x,p[i].y,p[i].z}));
    return electronic::sto3g(std::move(atoms),charge_);
  }

  double total(const Integrals& mol, const Unrestricted& hf) const {
    const double e = hf.energy+(mp2_ ? ump2(mol,hf,options_.frozen) : 0);
    if (!std::isfinite(e)) throw std::domain_error("Surface: nonfinite energy");
    return e;
  }

  double displaced(const geometry::Positions& p, const SpinDensity& start, std::size_t i, int k, double h) const {
    try {
      const auto mol = integrals(p);
      return total(mol,uhf(mol,spin_,options_,start));
    } catch (const std::runtime_error& e) {
      throw std::runtime_error("Surface: atom "+std::to_string(i)+" displaced "+
                               (h > 0 ? "+" : "-")+"xyz"[k]+" failed: "+e.what());
    }
  }
};

} // namespace molecular_science::open_shell
