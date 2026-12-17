// Nuclear reactions and networks of them: what the first minutes made, and what burns in stars.
//
// The rates are REACLIB's (Cyburt et al. 2010, ApJS 189, 240; the sets in data/reactions.inc, each with its source's label,
// made by tools/make_nuclear_data.py): with T₉ in 10⁹ K,
//
//   λ = Σ_sets exp(a₀ + a₁/T₉ + a₂/T₉^{1/3} + a₃T₉^{1/3} + a₄T₉ + a₅T₉^{5/3} + a₆ ln T₉),                  (1)
//
// in 1/s for a decay, cm³/(mol s) for two nuclei (N_A⟨σv⟩) and cm⁶/(mol² s) for three; a set marked as an electron's capture
// is multiplied by ρY_e. Only the way that releases energy is tabulated. The way back follows from detailed balance, with the
// masses and spins of nuclides.hpp (physis, fusion.hpp, eq. 2): the ground states alone, which is right below 10¹⁰ K for nuclei
// this light.
//
// A network holds chosen nuclides and every reaction among them. Its state is Y_i, nuclei of kind i for each baryon, and
//
//   dY_i/dt = Σ_r N_ir (F_r − B_r),  F_r = λ_r ρ^{n−1} Π Y/ΠN!,                                             (2)
//
// n the number of nuclei that meet. Released: ε = N_A Σ_r (Q_r − E_ν) (F_r − B_r) for each gram, Q from the atoms' masses, so that
// the positrons' annihilation is in it, E_ν what the neutrinos carry off.
//
// In a star the other charges quicken the reactions (physis, fusion.hpp, by Graboske et al. 1973); of three helium nuclei, the
// first two and then the third with the beryllium they make.
//
// Units: temperatures in K, densities in kg/m³.
//
// Checks: tests/check_nuclear.cpp.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <astronomy/nuclear/nuclides.hpp>
#include <calx/linalg/dense.hpp>
#include <physis/chemistry/fusion.hpp>

namespace astronomy::nuclear {

enum class Kind { strong, weak, electron_capture };

struct Reaction {
  std::vector<std::string_view> in, out;
  std::string_view source;                  // the label in REACLIB
  Kind kind = Kind::strong;
  double neutrino = 0;                      // mean energy, MeV
  std::vector<std::array<double, 7>> sets;  // (1)

  double rate(double temperature) const {
    const double t9 = temperature * 1e-9, c = std::cbrt(t9), l = std::log(t9);
    double sum = 0;
    for (const auto& a : sets) sum += std::exp(a[0] + a[1] / t9 + a[2] / c + a[3] * c + a[4] * t9 + a[5] * t9 * c * c + a[6] * l);
    return sum;
  }
  // MeV, from the atoms' masses
  double energy() const {
    double q = 0;
    for (const auto n : in) q += nuclide(n).excess;
    for (const auto n : out) q -= nuclide(n).excess;
    return q * 1e-3;
  }
  std::string text() const {
    std::string s;
    for (const auto n : in) s += (s.empty() ? "" : " + ") + std::string(n);
    s += " → ";
    for (std::size_t i = 0; i < out.size(); i++) s += (i ? " + " : "") + std::string(out[i]);
    return s;
  }
};

inline const std::vector<Reaction>& reactions() {
  static const std::vector<Reaction> all{
#include <astronomy/nuclear/data/reactions.inc>
  };
  return all;
}

// The one reaction of these nuclei, from any of its sources; `source` chooses among them.
inline const Reaction& reaction(std::vector<std::string_view> in, std::vector<std::string_view> out, std::string_view source = {}) {
  std::sort(in.begin(), in.end());
  std::sort(out.begin(), out.end());
  for (const Reaction& r : reactions()) {
    auto a = r.in, b = r.out;
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    if (a == in && b == out && (source.empty() || source == r.source)) return r;
  }
  throw std::invalid_argument("nuclear: no such reaction");
}

struct Conditions {
  double temperature = 0;                 // K
  double density = 0;                     // of baryons, kg/m³
  bool screened = false;                  // by the other charges, as in a star
  double electron_response = 1;           // θ_e, for screening
};

struct Rates {  // λ ρ^{n−1}/ΠN! of (2), each way, 1/s
  std::vector<double> on, back;
};

class Network {
 public:
  // Nuclides by name; every reaction among them, or those `wanted` accepts.
  explicit Network(std::vector<std::string_view> names, const std::function<bool(const Reaction&)>& wanted = {}) : names_(std::move(names)) {
    for (const auto n : names_) species_.push_back(&nuclide(n));
    for (const Reaction& r : reactions()) {
      Link l;
      l.reaction = &r;
      bool all = true;
      for (const auto n : r.in) { const auto i = find(n); if (i) l.in.push_back(*i); else all = false; }
      for (const auto n : r.out) { const auto i = find(n); if (i) l.out.push_back(*i); else all = false; }
      if (!all || (wanted && !wanted(r))) continue;
      l.same_in = repeats(l.in);
      l.same_out = repeats(l.out);
      l.q = r.energy() * physis::chemistry::mega_electron_volt;
      links_.push_back(std::move(l));
    }
  }

  std::size_t size() const { return names_.size(); }
  const std::vector<std::string_view>& names() const { return names_; }
  const Nuclide& species(std::size_t i) const { return *species_[i]; }
  std::optional<std::size_t> find(std::string_view name) const {
    const auto i = std::find(names_.begin(), names_.end(), name);
    return i == names_.end() ? std::nullopt : std::optional<std::size_t>(static_cast<std::size_t>(i - names_.begin()));
  }
  std::size_t index(std::string_view name) const { const auto i = find(name); if (!i) throw std::invalid_argument("nuclear::Network: " + std::string(name) + " is not here"); return *i; }
  std::size_t reaction_count() const { return links_.size(); }
  const Reaction& reaction(std::size_t r) const { return *links_[r].reaction; }

  double electrons(const std::vector<double>& y) const { double e = 0; for (std::size_t i = 0; i < size(); i++) e += species_[i]->Z * y[i]; return e; }  // Y_e
  double baryons(const std::vector<double>& y) const { double b = 0; for (std::size_t i = 0; i < size(); i++) b += species_[i]->A * y[i]; return b; }

  // The rates at one temperature and density. Y is asked for the electrons that captures need and for screening.
  Rates rates(const Conditions& c, const std::vector<double>& y) const {
    Rates out;
    out.on.resize(links_.size());
    out.back.assign(links_.size(), 0);
    const double kT = physis::units::si::boltzmann * c.temperature, rho = 1e-3 * c.density, ye = electrons(y);
    std::vector<double> g(size());  // states in a cm³, in moles
    for (std::size_t i = 0; i < size(); i++) g[i] = physis::chemistry::translational_states(species_[i]->states(), species_[i]->nuclear_mass(), c.temperature) * 1e-6 / physis::units::si::avogadro;
    physis::chemistry::ScreeningGas gas;
    if (c.screened) {
      double n = 0, z = 0, z2 = 0, z158 = 0;
      for (std::size_t i = 0; i < size(); i++) { const double Z = species_[i]->Z; n += y[i]; z += y[i] * Z; z2 += y[i] * Z * Z; z158 += y[i] * std::pow(Z, 1.58); }
      gas = {.density = c.density, .temperature = c.temperature, .ion_weight = 1 / n, .charge = z / n, .charge_squared = z2 / n, .charge_158 = z158 / n, .response = c.electron_response};
    }
    for (std::size_t r = 0; r < links_.size(); r++) {
      const Link& l = links_[r];
      double f = l.reaction->rate(c.temperature);
      if (l.reaction->kind == Kind::strong) {
        double ratio = std::exp(-l.q / kT) * l.same_out / l.same_in;
        for (const std::size_t i : l.in) ratio *= g[i];
        for (const std::size_t i : l.out) ratio /= g[i];
        out.back[r] = f * ratio * std::pow(rho, static_cast<double>(l.out.size()) - 1) / l.same_out;
      }
      if (l.reaction->kind == Kind::electron_capture) f *= rho * ye;
      if (c.screened && l.in.size() > 1) {
        double h = 0, before = species_[l.in[0]]->Z;
        for (std::size_t i = 1; i < l.in.size(); i++) { const double z = species_[l.in[i]]->Z; if (before * z > 0) h += physis::chemistry::screening_exponent(before, z, gas); before += z; }
        f *= std::exp(h);
      }
      out.on[r] = f * std::pow(rho, static_cast<double>(l.in.size()) - 1) / l.same_in;
    }
    return out;
  }

  // dY/dt of (2), added to `out`.
  void change(const Rates& k, const std::vector<double>& y, std::vector<double>& out) const {
    for (std::size_t r = 0; r < links_.size(); r++) {
      const Link& l = links_[r];
      double f = k.on[r], b = k.back[r];
      for (const std::size_t i : l.in) f *= y[i];
      if (b != 0) for (const std::size_t i : l.out) b *= y[i];
      const double net = f - b;
      for (const std::size_t i : l.in) out[i] -= net;
      for (const std::size_t i : l.out) out[i] += net;
    }
  }
  // Its derivative by Y, added to J, whose first row and column of the network are `at`.
  void jacobian(const Rates& k, const std::vector<double>& y, calx::linalg::Matrix& J, std::size_t at = 0) const {
    const auto side = [&](const std::vector<std::size_t>& from, const std::vector<std::size_t>& to, double rate) {
      if (rate == 0) return;
      for (std::size_t a = 0; a < from.size(); a++) {
        double p = rate;
        for (std::size_t b = 0; b < from.size(); b++) if (b != a) p *= y[from[b]];
        for (const std::size_t i : from) J(at + i, at + from[a]) -= p;
        for (const std::size_t i : to) J(at + i, at + from[a]) += p;
      }
    };
    for (std::size_t r = 0; r < links_.size(); r++) { side(links_[r].in, links_[r].out, k.on[r]); side(links_[r].out, links_[r].in, k.back[r]); }
  }
  // How often each reaction runs, net, for each baryon and second.
  std::vector<double> runs(const Rates& k, const std::vector<double>& y) const {
    std::vector<double> out(links_.size());
    for (std::size_t r = 0; r < links_.size(); r++) {
      double f = k.on[r], b = k.back[r];
      for (const std::size_t i : links_[r].in) f *= y[i];
      for (const std::size_t i : links_[r].out) b *= y[i];
      out[r] = f - b;
    }
    return out;
  }
  // What they release to the matter and what neutrinos take, W/kg.
  struct Release { double heat = 0, neutrinos = 0; };
  Release release(const Rates& k, const std::vector<double>& y) const {
    Release e;
    const auto n = runs(k, y);
    const double per = 1e3 * physis::units::si::avogadro;
    for (std::size_t r = 0; r < links_.size(); r++) {
      const double nu = links_[r].reaction->neutrino * physis::chemistry::mega_electron_volt;
      e.heat += per * n[r] * (links_[r].q - nu);
      e.neutrinos += per * n[r] * nu;
    }
    return e;
  }

 private:
  struct Link {
    const Reaction* reaction = nullptr;
    std::vector<std::size_t> in, out;
    double same_in = 1, same_out = 1, q = 0;
  };
  static double repeats(const std::vector<std::size_t>& v) {
    double p = 1;
    for (std::size_t i = 0; i < v.size(); i++) { double same = 1; for (std::size_t j = 0; j < i; j++) same += v[j] == v[i]; p *= same; }
    return p;
  }
  std::vector<std::string_view> names_;
  std::vector<const Nuclide*> species_;
  std::vector<Link> links_;
};

}  // namespace astronomy::nuclear
