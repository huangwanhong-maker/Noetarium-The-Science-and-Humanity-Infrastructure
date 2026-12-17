// How the universe became transparent, and later was ionised again: the electrons, the temperature of the gas,
// the optical depth, and the two epochs the sound waves of the hot gas are measured from.
//
// Recombination after Peebles (1968, ApJ 153, 1) and Zel'dovich, Kurt and Sunyaev (1968), in the form of RECFAST
// 1.5 (Seager, Sasselov and Scott 1999, ApJ 523, L1; 2000, ApJS 128, 407; Wong, Moss and Scott 2008, MNRAS 386,
// 1023; Scott and Moss 2009, MNRAS 397, 445). An atom that forms in its ground state frees a photon that ionises
// another, so hydrogen recombines by way of its second shell, from which an atom comes down by two photons (8.22 per
// second) or by a Lyman-α photon that the expansion reddens out of the line before it is taken up again. With
// x_p = n_p/n_H, n = n_H and T the gas's temperature,
//
//   dx_p/dt = −[x_e x_p n α − β (1 − x_p) e^{−E₂₁/kT}] C,  C = (1 + KΛn(1 − x_p))/(1 + K(Λ + β)n(1 − x_p)),        (1)
//
// K = λ_α³/(8πH); α the recombination coefficient to the excited states (Péquignot, Petitjean and Boisson 1991)
// and β the photoionisation from n = 2 in detailed balance with it. Helium's first electron comes back by its
// singlets and its triplets, with the hydrogen already neutral taking up its resonance photons (Kholupenko, Ivanchik
// and Varshalovich 2007; Switzer and Hirata 2008); its second earlier, in equilibrium (Saha). The gas is held at the
// light's temperature by Compton scattering until few electrons are left:
//
//   dT/dt = −2HT + (8σ_T u_γ/3m_e c) x_e/(1 + f_He + x_e) (T_γ − T).                                        (2)
//
// Two numbers in the published scheme stand for what the three levels leave out: a factor on α (1.125) and two
// small Gaussians on K, fitted by its authors to the many-level computations of Rubiño-Martín, Chluba and Sunyaev;
// with them x_e is within a part in a thousand or so of those computations where it matters. They are used here as
// published, and `corrected = false` leaves both out, for what the three levels give alone.
//
// Reionisation: hydrogen and helium's first electron around z_re, x_e rising as a hyperbolic tangent in (1 + z)^{3/2}
// of width Δz = 0.5, and helium's second at z = 3.5 (Lewis 2008, PRD 78, 023002), z_re found from the optical depth.
//
// From the electrons:
//   κ(z) = ∫ n_e σ_T c dt, the optical depth from today; the last scattering z_* where κ = 1 without reionisation;
//   the drag epoch z_d where ∫ κ̇/R = 1, R = 3ρ_b/(4ρ_γ), when the baryons leave the light (Hu and Sugiyama 1996);
//   r_s(z) = ∫ c dη/√(3(1 + R)), how far sound has come.
//
// All redshifts run from 10⁴ (full ionisation) to 0. Units: SI inside; r_s in Mpc.
//
// Checks: tests/check_recombination.cpp.

#pragma once

#include <algorithm>
#include <cmath>
#include <functional>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <astronomy/cosmology/contents.hpp>
#include <calx/approximation/spline.hpp>
#include <calx/integrators/radau.hpp>
#include <calx/solvers/roots.hpp>
#include <physis/thermodynamics/ionisation.hpp>

namespace astronomy::cosmology {

inline constexpr double thomson_cross_section = 6.6524587321e-29;  // σ_T, m² (CODATA 2018)
inline constexpr double hydrogen_mass = 1.673575e-27;              // of the atom, kg
inline constexpr double helium_hydrogen_mass_ratio = 3.9715;       // m(⁴He)/m(¹H)

namespace levels {  // wavenumbers of the levels, 1/m (NIST, as RECFAST has them)
inline constexpr double hydrogen_ionisation = 1.096787737e7;
inline constexpr double hydrogen_lyman_alpha = 8.225916453e6;
inline constexpr double helium_ionisation = 1.98310772e7;
inline constexpr double helium_second_ionisation = 4.389088863e7;
inline constexpr double helium_2s = 1.66277434e7, helium_2p = 1.71134891e7;                        // singlets
inline constexpr double helium_triplet_2s = 1.5985597526e7, helium_triplet_2p = 1.690871466e7;    // triplets
inline constexpr double helium_triplet_2s_ionisation = 3.8454693845e6;
}  // namespace levels

struct RecombinationOptions {
  bool corrected = true;  // the published factor on α and the Gaussians on K
  double tolerance = 1e-8;
};

class Recombination {
 public:
  using Options = RecombinationOptions;

  explicit Recombination(const Contents& c, const Options& o = {}) : contents_(c), universe_(universe(c)) {
    helium_ = c.helium / (helium_hydrogen_mass_ratio * (1 - c.helium));  // n_He/n_H
    hydrogen_today_ = (1 - c.helium) * c.baryons * critical_density_per_h2() / hydrogen_mass;
    solve(o);
    find_reionisation();
  }

  const Contents& contents() const { return contents_; }
  const physis::gravitation::Universe& expansion() const { return universe_; }
  double helium_fraction() const { return helium_; }               // n_He/n_H
  double hydrogen_today() const { return hydrogen_today_; }         // nuclei per m³
  double reionisation_redshift() const { return z_reion_; }

  // Electrons for each hydrogen nucleus: after recombination alone, and with reionisation.
  double recombined(double z) const {
    const double l = std::log1p(z);
    if (l >= last_) return 1 + 2 * helium_;
    return electrons_(l);
  }
  double electrons(double z) const { return std::max(0.0, recombined(z) + reionised(z) * (1 - recombined(z) / ceiling(z))); }
  // the gas's temperature, K (the heating by reionisation is not in it)
  double gas_temperature(double z) const { const double l = std::log1p(z); return contents_.temperature * (1 + z) * (l >= last_ ? 1 : std::exp(gas_(l))); }

  // a n_e σ_T, 1/Mpc: the rate of scattering in conformal time.
  double opacity(double z, bool with_reionisation = true) const {
    return (with_reionisation ? electrons(z) : recombined(z)) * hydrogen_today_ * (1 + z) * (1 + z) * thomson_cross_section * megaparsec;
  }
  // κ(z) from today.
  double optical_depth(double z, bool with_reionisation = true) const {
    return over_conformal(z, [&](double w) { return opacity(w, with_reionisation); });
  }

  // 3ρ_b/(4ρ_γ).
  double baryon_loading(double z) const { return 0.75 * contents_.baryons / photon_density_parameter(contents_) / (1 + z); }
  double last_scattering() const {
    return calx::solvers::brent([&](double z) { return optical_depth(z, false) - 1; }, 700, 1600, 1e-10).x;
  }
  double drag_epoch() const {
    return calx::solvers::brent([&](double z) { return over_conformal(z, [&](double w) { return opacity(w, false) / baryon_loading(w); }) - 1; }, 700, 1600, 1e-10).x;
  }
  // how far sound has come by z, comoving Mpc
  double sound_horizon(double z) const {
    const double s = std::sqrt(1 / (1 + z));  // in √a from the beginning
    double sum = 0;
    for (double hi = s; hi > 1e-9; hi /= 8)
      sum += calx::quadrature::integrate([&](double q) { const double a = q * q; return 2 / (q * q * q * universe_.expansion(a)) / std::sqrt(3 * (1 + baryon_loading(1 / a - 1))); }, hi / 8, hi, 0, 1e-12).value;
    return sum * universe_.hubble_distance() / megaparsec;
  }

 private:
  Contents contents_;
  physis::gravitation::Universe universe_;
  double helium_ = 0, hydrogen_today_ = 0, last_ = 0, z_reion_ = 0;
  calx::approximation::Spline electrons_, gas_;  // in ln(1 + z)

  // ∫ f dη (Mpc) from z to today
  template <class F>
  double over_conformal(double z, F&& f) const {
    // ln a, in pieces short beside the fall of the electrons
    const double l1 = std::log1p(z);
    const int n = std::max(8, static_cast<int>(std::ceil(l1 / 0.1)));
    double sum = 0;
    for (int i = 0; i < n; i++)
      sum += calx::quadrature::integrate([&](double l) { const double w = std::expm1(l); return f(w) * (1 + w) / universe_.expansion(1 / (1 + w)); }, l1 * i / n, l1 * (i + 1) / n, 1e-14, 1e-9).value;
    return sum * universe_.hubble_distance() / megaparsec;
  }

  // the most electrons the gas of z = 4 to 800 can free by this reionisation
  double ceiling(double z) const { return z < 10 ? 1 + 2 * helium_ : 1 + helium_; }
  double step(double z, double at, double width) const {
    const double y = std::pow(1 + z, 1.5), y0 = std::pow(1 + at, 1.5), dy = 1.5 * std::sqrt(1 + at) * width;
    return 0.5 * (1 + std::tanh((y0 - y) / dy));
  }
  double reionised(double z) const {
    if (z_reion_ <= 0 || z > 100) return 0;
    return (1 + helium_) * step(z, z_reion_, 0.5) + helium_ * step(z, 3.5, 0.5);
  }
  void find_reionisation() {
    if (contents_.optical_depth <= 0) return;
    const auto depth = [&](double z) { z_reion_ = z; return optical_depth(100) - optical_depth(100, false) - contents_.optical_depth; };
    // what is left of recombination's electrons is not counted in the optical depth of reionisation
    z_reion_ = calx::solvers::brent(depth, 3, 60, 1e-10).x;
  }

  void solve(const Options& o) {
    namespace pt = physis::thermodynamics;
    using std::numbers::pi;
    const double c = physis::units::si::speed_of_light, h = physis::units::si::planck, k = physis::units::si::boltzmann, me = pt::codata2018::electron_mass;
    const double hck = h * c / k;  // K m
    const double T0 = contents_.temperature, f = helium_;
    // the last step of equilibrium: helium's second electron (Saha), and the start of the equations
    const double first = std::log1p(1e4), begin = std::log1p(3400.0);
    const auto density = [&](double z) { return hydrogen_today_ * (1 + z) * (1 + z) * (1 + z); };
    const auto phase = [&](double T) { return std::pow(2 * pi * me * k * T / (h * h), 1.5); };
    std::vector<double> x, xe, lt;
    const double d = 2e-3;  // of the table, in ln(1 + z)
    const int total = static_cast<int>(std::ceil(first / d));
    const double fudge = o.corrected ? 1.125 : 1;
    const double A2s = 8.2245809, A2s_he = 51.3;
    const auto rates = [&](double l, const std::vector<double>& y, std::vector<double>& out) {
      const double z = std::expm1(l), xp = y[0], xhe = y[1], T = std::max(y[2], 0.1) * T0 * (1 + z), Tg = T0 * (1 + z);  // y₂ = T/T_γ
      const double n = density(z), nhe = f * n, H = universe_.hubble(1 / (1 + z)), xel = std::max(xp + f * xhe, 0.0);
      const double phase_space = phase(T);
      // hydrogen
      const double t4 = T / 1e4, alpha = fudge * 1e-19 * 4.309 * std::pow(t4, -0.6166) / (1 + 0.6703 * std::pow(t4, 0.5300));
      const double beta = alpha * phase_space * std::exp(-hck * (levels::hydrogen_ionisation - levels::hydrogen_lyman_alpha) / T);
      double K = std::pow(levels::hydrogen_lyman_alpha, -3) / (8 * pi * H);
      if (o.corrected) K *= 1 - 0.14 * std::exp(-std::pow((l - 7.28) / 0.18, 2)) + 0.079 * std::exp(-std::pow((l - 6.73) / 0.33, 2));
      const double neutral = std::max(1 - xp, 0.0), net = xel * xp * n * alpha - beta * (1 - xp) * std::exp(-hck * levels::hydrogen_lyman_alpha / T);
      out[0] = net * (1 + K * A2s * n * neutral) / (1 + K * (A2s + beta) * n * neutral) / H;
      // helium, singlets
      const double s0 = std::sqrt(T / 3), s1 = std::sqrt(T / std::pow(10.0, 5.114));
      const double alpha_he = std::pow(10.0, -16.744) / (s0 * std::pow(1 + s0, 1 - 0.711) * std::pow(1 + s1, 1 + 0.711));
      const double beta_he = 4 * alpha_he * phase_space * std::exp(-hck * (levels::helium_ionisation - levels::helium_2s) / T);
      const double bolt = std::exp(std::min(hck * (levels::helium_2p - levels::helium_2s) / T, 680.0)), nhe1 = nhe * std::max(1 - xhe, 1e-12);
      const double As = 1.798287e9, At = 177.58;
      const double tau_s = As * 3 * nhe1 / (8 * pi * H * std::pow(levels::helium_2p, 3)), escape_s = tau_s < 1e-7 ? 1 : -std::expm1(-tau_s) / tau_s;
      // what the hydrogen already neutral takes out of helium's line, per decay
      const auto taken = [&](double A, double line, double sigma, double p, double q) {
        if (neutral < 1e-9) return 0.0;
        const double doppler = c * line * std::sqrt(2 * k * T / (hydrogen_mass * helium_hydrogen_mass_ratio * c * c));
        const double gamma = 3 * A * f * std::max(1 - xhe, 0.0) * c * c / (std::sqrt(pi) * sigma * 8 * pi * doppler * neutral) / std::pow(c * line, 2);
        return A / (1 + p * std::pow(gamma, q));
      };
      const double Khe = 1 / ((As * escape_s + taken(As, levels::helium_2p, 1.436289e-22, 0.36, 0.86)) * 3 * nhe1);
      const double net_he = xel * xhe * n * alpha_he - beta_he * (1 - xhe) * std::exp(-hck * levels::helium_2s / T);
      out[1] = net_he * (1 + Khe * A2s_he * nhe1 * bolt) / (1 + Khe * (A2s_he + beta_he) * nhe1 * bolt) / H;
      // and triplets
      const double alpha_t = std::pow(10.0, -16.306) / (s0 * std::pow(1 + s0, 1 - 0.761) * std::pow(1 + s1, 1 + 0.761));
      const double beta_t = alpha_t * 4.0 / 3 * phase_space * std::exp(-hck * levels::helium_triplet_2s_ionisation / T);
      const double tau_t = At * 3 * nhe1 / (8 * pi * H * std::pow(levels::helium_triplet_2p, 3)), escape_t = tau_t < 1e-7 ? 1 : -std::expm1(-tau_t) / tau_t;
      const double down = (At * escape_t + taken(At, levels::helium_triplet_2p, 1.484872e-22, 0.66, 0.9) / 3) * std::exp(-hck * (levels::helium_triplet_2p - levels::helium_triplet_2s) / T);
      if (down > 0) out[1] += (xel * xhe * n * alpha_t - 3 * beta_t * (1 - xhe) * std::exp(-hck * levels::helium_triplet_2s / T)) * down / (beta_t + down) / H;
      // the gas, as the ratio of its temperature to the light's: d ln(1+z) = −H dt
      const double compton = 8 * thomson_cross_section * physis::radiation::radiation_energy_density(Tg) / (3 * me * c * H) * xel / (1 + f + xel);
      out[2] = compton * (y[2] - 1) + y[2];
    };
    // equilibrium where the equations begin
    const double z0 = std::expm1(begin), n0 = density(z0);
    const std::vector<pt::Element> gas{{{h * c * levels::hydrogen_ionisation}, {2, 1}}, {{h * c * levels::helium_ionisation, h * c * levels::helium_second_ionisation}, {1, 2, 1}}};
    const auto start = pt::ionise(gas, std::vector<double>{n0, f * n0}, T0 * (1 + z0));
    std::vector<double> y{start.fractions[0][1], start.fractions[1][1], 1};
    // the table from today's end; filled backwards
    x.resize(total + 1); xe.resize(total + 1); lt.resize(total + 1);
    for (int i = 0; i <= total; i++) x[i] = first * i / total;
    int next = total;
    for (; next >= 0 && x[next] >= begin; next--) {
      const double z = std::expm1(x[next]), n = density(z);
      const auto s = pt::ionise(gas, std::vector<double>{n, f * n}, T0 * (1 + z));
      xe[next] = s.electrons / n;
      lt[next] = 0;
    }
    calx::integrators::RadauOptions ro;
    ro.relative = o.tolerance;
    ro.absolutes = {1e-11, 1e-11, 1e-9};
    ro.maximum_step = 4 * d;
    // time runs forwards, ln(1 + z) backwards: integrate in u = begin − ln(1 + z)
    calx::integrators::radau([&](double u, const std::vector<double>& v, std::vector<double>& dv) { rates(begin - u, v, dv); for (double& i : dv) i = -i; }, {}, 0, y, begin, ro,
                             [&](const calx::integrators::RadauStep& st) {
                               while (next >= 0 && begin - x[next] <= st.t1 + 1e-13) {
                                 const double u = std::min(begin - x[next], st.t1);
                                 xe[next] = std::max(st.at(u, 0), 0.0) + f * std::max(st.at(u, 1), 0.0);
                                 lt[next] = std::log(st.at(u, 2));
                                 next--;
                               }
                               return true;
                             });
    if (next >= 0) throw std::runtime_error("Recombination: the equations did not reach today");
    last_ = first;
    electrons_ = calx::approximation::Spline(x, xe);
    gas_ = calx::approximation::Spline(x, lt);
  }
};

}  // namespace astronomy::cosmology
