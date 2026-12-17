// The first nuclei: how the universe's first minutes made helium, deuterium and a trace of lithium (Alpher, Bethe and Gamow
// 1948; Wagoner, Fowler and Hoyle 1967, ApJ 148, 3; Weinberg 1972, Gravitation and Cosmology, §15.7; Pitrou et al. 2018,
// Phys. Rep. 754, 1, hereafter P18n).
//
// The stage. Light, electrons and positrons share one temperature T and keep their entropy as space grows,
// s_em(T)a³ = const, so that the positrons, when they go, warm the light by (11/4)^{1/3} over the neutrinos, who parted
// before (T_ν ∝ 1/a). Space grows by H² = 8πG(ρ_γ + ρ_e + ρ_ν)/3, with ρ_ν raised by N_eff/3 for the little warmth the neutrinos
// did catch. Baryons weigh nothing in this, and are n_b = η n_γ today.
//
// Neutrons turn into protons and back by n + ν ⇄ p + e⁻, n + e⁺ ⇄ p + ν̄ and n ⇄ p + e⁻ + ν̄. With Q = m_n − m_p, q the neutrino's
// energy (that of an antineutrino negative) and E = Q + q the electron's (a positron's negative),
//
//   λ_{n→p} = K ∫ √(1 − m²/E²) E² q² dq / [(1 + e^{q/kT_ν})(1 + e^{−E/kT})],  λ_{p→n} = K ∫ … / [(1 + e^{−q/kT_ν})(1 + e^{E/kT})],   (1)
//
// over all q with |E| > m (Weinberg's 15.7.14–18). K is fixed by the neutron's life in empty space, 1/τ = K ∫₀^{Q−m}. An
// electron that meets the proton feels its charge: where E > 0 the integrand bears Fermi's factor x/(1 − e^{−x}), x =
// 2πα/β, and everywhere the radiative correction 1 + αC/2π at no temperature (Sirlin 1967, Phys. Rev. 164, 1767; Dicus et al. 1982,
// PRD 26, 2694, eqs. 2.14–2.16, whose polynomial stands for the dilogarithm taken here).
// Together they raise helium by a hundredth of itself.
//
// Nuclei follow the network of nuclear/network.hpp: 23 nuclear reactions among n, p, ²H, ³H, ³He, ⁴He, ⁶Li, ⁷Li and ⁷Be from
// T = 8 GK, before which they are in equilibrium, to 0.01 GK. ³H becomes ³He and ⁷Be ⁷Li long after.
//
// Left out: the nucleons' recoil and weak magnetism (+0.0012 in Y_P), the warm gas's own radiative corrections (+0.0003) and the
// plasma's (+0.0001) (Lopez and Turner 1999, PRD 59, 103502, Table II); while N_eff = 3.046 counts the neutrinos' last warmth in the
// expansion (+0.0006) and not in their spectra, which takes most of it back. So Y_P here comes about 0.001 low. Deuterium depends on
// d + d and d + p, whose rates the codes take from different fits: their answers spread from 2.44 to 2.60 × 10⁻⁵.
//
// Units: K, s, and numbers of nuclei per baryon or per hydrogen.
//
// Checks: tests/check_nucleosynthesis.cpp.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <astronomy/cosmology/contents.hpp>
#include <astronomy/nuclear/network.hpp>
#include <calx/approximation/spline.hpp>
#include <calx/integrators/radau.hpp>
#include <calx/linalg/dense.hpp>
#include <calx/quadrature/gauss.hpp>
#include <calx/special_functions/dilogarithm.hpp>
#include <physis/chemistry/fusion.hpp>
#include <physis/radiation/planck.hpp>
#include <physis/thermodynamics/quantum_gas.hpp>

namespace astronomy::cosmology {

struct NucleosynthesisOptions {
  double neutron_life = 878.4;  // s (Particle Data Group 2022: 878.4 ± 0.5)
  bool corrected = true;        // the Coulomb and radiative corrections of (1)
  double tolerance = 1e-8;
  double begin = 1e11, end = 1e7;                                // K; nuclei begin at 8 × 10⁹
  std::function<double(const nuclear::Reaction&)> scale;          // a reaction's rate times this
};

// Light, electrons and positrons, and the neutrinos that parted from them, against the temperature of light.
class EarlyThermal {
 public:
  EarlyThermal() {
    namespace pt = physis::thermodynamics;
    const int n = 480;
    std::vector<double> l(n + 1), e(n + 1), s(n + 1);
    for (int i = 0; i <= n; i++) {
      l[i] = first + (last - first) * i / n;
      const auto g = pt::gas_integrals(pt::Statistics::fermi, pt::rest_energy_ratio(pt::codata2018::electron_mass, std::exp(l[i])), 0, 1e-11);
      e[i] = 2 + 4 * pt::effective_energy_freedom(g);  // light's two, and electrons' and positrons' two each
      s[i] = 2 + 4 * pt::effective_entropy_freedom(g);
    }
    energy_ = calx::approximation::Spline(l, e);
    entropy_ = calx::approximation::Spline(l, s);
  }
  // effective numbers of kinds of light in T⁴ and in T³
  double energy_freedom(double T) const { const double l = std::log(T); return l <= first ? 2 : energy_(std::min(l, last)); }
  double entropy_freedom(double T) const { const double l = std::log(T); return l <= first ? 2 : entropy_(std::min(l, last)); }
  // d ln s/d ln T
  double entropy_slope(double T) const { const double l = std::log(T); return 3 + (l <= first || l >= last ? 0 : entropy_.derivative(l) / entropy_(l)); }
  // T_ν/T
  double neutrino_ratio(double T) const { return std::cbrt(entropy_freedom(T) / 5.5); }
  static const EarlyThermal& shared() { static const EarlyThermal t; return t; }

 private:
  static constexpr double first = 17.7, last = 26.5;  // ln K: 5 × 10⁷ to 3 × 10¹¹
  calx::approximation::Spline energy_, entropy_;
};

// λ_{n→p} and λ_{p→n} of (1) for one temperature of light and one of neutrinos, 1/s.
struct WeakRates {
  double neutron_to_proton = 0, proton_to_neutron = 0;
};
class WeakInteraction {
 public:
  WeakInteraction(double life, bool corrected) : corrected_(corrected) {
    double sum = 0;
    const auto rule = calx::quadrature::gauss_legendre(40);
    // the decay in empty space: the electron's momentum p = √(E² − 1) as the variable, E from 1 to Q
    const double top = std::sqrt(gap * gap - 1);
    sum = rule.on(0, top, [&](double p) { const double E = std::sqrt(p * p + 1), q = E - gap; return p * p * q * q * factor(E, q); });
    strength_ = 1 / (life * sum);
  }
  WeakRates at(double temperature, double neutrino_temperature) const {
    const double z = 1 / thermal(temperature), zn = 1 / thermal(neutrino_temperature);
    static const auto rule = calx::quadrature::gauss_legendre(16);
    WeakRates r;
    // the electron's side, E = √(p² + 1), and the positron's, E = −√(p² + 1)
    const double end = 40 * std::max({1.0, 1 / z, 1 / zn}) + 10;
    for (const double side : {1.0, -1.0}) {
      // panels that follow the temperature, and the decay's own range
      double a = 0;
      const double unit = std::min({0.5, 2 / z, 2 / zn});
      while (a < end) {
        const double b = std::min(end, a + std::max(unit, 0.15 * a));
        const auto f = [&](double p, bool back) {
          const double E = side * std::sqrt(p * p + 1), q = E - gap, s = back ? -1 : 1;
          const double weigh = p * p * q * q * factor(E, q);
          return weigh / ((1 + std::exp(s * q * zn)) * (1 + std::exp(-s * E * z)));
        };
        // the neutrino's threshold q = 0 is passed smoothly, since q² vanishes there
        r.neutron_to_proton += rule.on(a, b, [&](double p) { return f(p, false); });
        r.proton_to_neutron += rule.on(a, b, [&](double p) { return f(p, true); });
        a = b;
      }
    }
    r.neutron_to_proton *= strength_;
    r.proton_to_neutron *= strength_;
    return r;
  }
  static constexpr double gap = 1.29333236 / 0.51099895;  // (m_n − m_p)/m_e

  // kT/(m_e c²)
  static double thermal(double temperature) {
    namespace pt = physis::thermodynamics;
    return 1 / pt::rest_energy_ratio(pt::codata2018::electron_mass, temperature);
  }

 private:
  bool corrected_ = true;
  double strength_ = 0;
  // Fermi's factor for an electron beside a proton, and 1 + αC/2π; energies in m_e
  double factor(double E, double q) const {
    if (!corrected_) return 1;
    using std::numbers::pi;
    const double a = physis::chemistry::fine_structure, e = std::fabs(E), beta = std::sqrt(std::max(1e-18, 1 - 1 / (e * e))), y = std::max(std::fabs(q), 1e-12);
    double f = 1;
    if (E > 0) { const double x = 2 * pi * a / beta; f = x / -std::expm1(-x); }
    const double R = beta < 1e-4 ? 1 + beta * beta / 3 : std::atanh(beta) / beta, b = beta;
    const double C = 40 + 4 * (R - 1) * (y / (3 * e) - 1.5 + std::log(2 * y)) + R * (2 * (1 + b * b) + y * y / (6 * e * e) - 4 * b * R) -
                     (b < 1e-4 ? 8 : 4 / b * calx::special_functions::dilogarithm(2 * b / (1 + b)));
    return f * (1 + a / (2 * pi) * C);
  }
};

struct PrimordialElements {
  double helium = 0;                     // 4Y(⁴He), the share of baryons in it, as nucleosynthesis counts Y_P
  double deuterium = 0, helium3 = 0, lithium7 = 0, lithium6 = 0;  // per hydrogen, after the decays
  double baryons_per_photon = 0;         // η
  double neutrons_frozen = 0;            // n/(n + p) at T = 8 GK
  std::vector<double> temperature, time;           // the course: K, s
  std::vector<std::vector<double>> abundance;      // Y of n, p, d, t, ³He, ⁴He, ⁶Li, ⁷Li, ⁷Be at each
  // the share of baryons by atomic weights, as recombination counts helium
  double helium_by_weight() const { const double f = helium / 4, m = nuclear::nuclide("he4").atomic_mass(), h = nuclear::nuclide("p").atomic_mass(); return f * m / (f * m + (1 - helium) * h); }
};

inline PrimordialElements primordial_elements(const Contents& c, const NucleosynthesisOptions& o = {}) {
  using std::numbers::pi;
  namespace pt = physis::thermodynamics;
  const EarlyThermal& stage = EarlyThermal::shared();
  const WeakInteraction weak(o.neutron_life, o.corrected);
  PrimordialElements out;
  // baryons today by the weight of hydrogen with its helium
  const double mh = nuclear::nuclide("p").atomic_mass(), mhe = nuclear::nuclide("he4").atomic_mass(), share = 0.247;
  const double per = (1 - share) * mh + share * mhe / 4, baryons = c.baryons * critical_density_per_h2() / per;
  const double photons = physis::radiation::photon_density(c.temperature);
  out.baryons_per_photon = baryons / photons;
  const double entropy_today = 2 * c.temperature * c.temperature * c.temperature;  // s_em ∝ g_s T³
  const auto baryon_density = [&](double T) { return baryons * stage.entropy_freedom(T) * T * T * T / entropy_today; };  // 1/m³
  const auto hubble = [&](double T) {
    const double tn = stage.neutrino_ratio(T), unit = physis::radiation::radiation_energy_density(T) / 2;  // of one kind of light
    const double rho = unit * (stage.energy_freedom(T) + 7.0 / 4 * c.neutrinos * tn * tn * tn * tn) / std::pow(physis::units::si::speed_of_light, 2) + baryon_density(T) * per;
    return std::sqrt(8 * pi * physis::spacetime::gravitational_constant * rho / 3);
  };
  // weak rates on a web of temperatures
  const double l0 = std::log(o.begin), l1 = std::log(o.end);
  const int n = 360;
  std::vector<double> lt(n + 1), np(n + 1), pn(n + 1);
  for (int i = 0; i <= n; i++) {
    lt[i] = l1 + (l0 - l1) * i / n;
    const double T = std::exp(lt[i]);
    const auto w = weak.at(T, T * stage.neutrino_ratio(T));
    np[i] = std::log(w.neutron_to_proton);
    pn[i] = std::log(std::max(w.proton_to_neutron, 1e-280));
  }
  const calx::approximation::Spline to_p(lt, np), to_n(lt, pn);
  const auto weak_at = [&](double T) { const double l = std::log(T); return WeakRates{std::exp(to_p(l)), std::exp(to_n(l))}; };
  // the variable is u = −ln T, and dt = (d ln s/d ln T)/(3H) du
  const auto clock = [&](double T) { return stage.entropy_slope(T) / (3 * hubble(T)); };

  // from 10¹¹ K to 8 × 10⁹ K neutrons and protons alone
  double neutrons = 0, time = 0;
  constexpr double nuclei = 8e9;
  {
    const auto w = weak_at(o.begin);
    neutrons = w.proton_to_neutron / (w.proton_to_neutron + w.neutron_to_proton);
    calx::integrators::RadauOptions ro;
    ro.relative = o.tolerance; ro.absolute = 1e-12;
    const auto f = [&](double u, const std::vector<double>& y, std::vector<double>& d) {
      const double T = std::exp(-u), k = clock(T);
      const auto r = weak_at(T);
      d[0] = k * (r.proton_to_neutron * (1 - y[0]) - r.neutron_to_proton * y[0]);
      d[1] = k;
    };
    const auto r = calx::integrators::radau(f, {}, -l0, {neutrons, 0.5 / hubble(o.begin)}, -std::log(nuclei), ro, [](const auto&) { return true; });
    neutrons = r.y[0]; time = r.y[1];
  }
  out.neutrons_frozen = neutrons;

  const nuclear::Network net({"n", "p", "d", "t", "he3", "he4", "li6", "li7", "be7"}, [](const nuclear::Reaction& r) { return r.kind == nuclear::Kind::strong; });
  const std::size_t m = net.size();
  std::vector<double> y(m + 1, 0);
  y[0] = neutrons; y[1] = 1 - neutrons; y[m] = time;
  {
    // deuterium in equilibrium to begin with
    const double q = nuclear::reaction({"n", "p"}, {"d"}).energy() * physis::chemistry::mega_electron_volt, T = nuclei;
    const auto g = [&](const char* s) { return physis::chemistry::translational_states(nuclear::nuclide(s).states(), nuclear::nuclide(s).nuclear_mass(), T); };
    y[2] = y[0] * y[1] * baryon_density(T) * g("d") / (g("n") * g("p")) * std::exp(q / (physis::units::si::boltzmann * T));
  }
  const auto rates_at = [&](double T) {
    auto k = net.rates({.temperature = T, .density = baryon_density(T) * per}, y);
    if (o.scale) for (std::size_t r = 0; r < net.reaction_count(); r++) { const double s = o.scale(net.reaction(r)); k.on[r] *= s; k.back[r] *= s; }
    return k;
  };
  const auto f = [&](double u, const std::vector<double>& a, std::vector<double>& d) {
    const double T = std::exp(-u), k = clock(T);
    std::fill(d.begin(), d.end(), 0.0);
    net.change(rates_at(T), a, d);
    const auto w = weak_at(T);
    const double turn = w.proton_to_neutron * a[1] - w.neutron_to_proton * a[0];
    d[0] += turn; d[1] -= turn; d[m] = 1;
    for (double& v : d) v *= k;
  };
  const auto jacobian = [&](double u, const std::vector<double>& a, calx::linalg::Matrix& J) {
    const double T = std::exp(-u), k = clock(T);
    std::fill(J.a.begin(), J.a.end(), 0.0);
    net.jacobian(rates_at(T), a, J);
    const auto w = weak_at(T);
    J(0, 0) -= w.neutron_to_proton; J(1, 0) += w.neutron_to_proton; J(0, 1) += w.proton_to_neutron; J(1, 1) -= w.proton_to_neutron;
    for (double& v : J.a) v *= k;
  };
  calx::integrators::RadauOptions ro;
  ro.relative = o.tolerance;
  ro.absolute = 1e-9 * o.tolerance;  // lithium is a part in 10¹⁰
  ro.first_step = 1e-6;
  const auto keep = [&](double u, const std::vector<double>& a) { out.temperature.push_back(std::exp(-u)); out.time.push_back(a[m]); out.abundance.emplace_back(a.begin(), a.begin() + static_cast<std::ptrdiff_t>(m)); };
  keep(-std::log(nuclei), y);
  const auto r = calx::integrators::radau(f, jacobian, -std::log(nuclei), y, -std::log(o.end), ro, [&](const calx::integrators::RadauStep& s) { keep(s.t1, s.y1); return true; });
  const auto& z = r.y;
  const auto at = [&](const char* s) { return z[net.index(s)]; };
  const double hydrogen = at("p") + at("n");
  out.helium = 4 * at("he4");
  out.deuterium = at("d") / hydrogen;
  out.helium3 = (at("he3") + at("t")) / hydrogen;
  out.lithium7 = (at("li7") + at("be7")) / hydrogen;
  out.lithium6 = at("li6") / hydrogen;
  return out;
}

}  // namespace astronomy::cosmology
