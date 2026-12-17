// The sound waves of the early universe, and how matter gathered: the linear perturbations of light, baryons, cold
// dark matter and neutrinos in an expanding flat space (Ma and Bertschinger 1995, ApJ 455, 7, hereafter MB95; the
// equations are theirs in the synchronous gauge of the cold matter, eqs. 21, 42, 49, 56–57, 63–64 and 66–67).
//
// For each wavenumber k the system holds the metric's η, the contrast δ_c of cold matter, δ_b and θ_b of the
// baryons, the multipoles of light's intensity F_ℓ and polarisation G_ℓ (Thomson scattering), of the massless
// neutrinos N_ℓ, and Ψ_ℓ(q) of the massive ones at the nodes q_i of a Gauss rule. With a dot for d/dη and
// conformal H = aH:
//
//   ḣ = (2/H)(k²η + 4πGa² δρ),  k²η̇ = 4πGa² (ρ + P)θ,                                              (MB95 21a, b)
//
// and for light δ_γ = F₀, θ_γ = (3/4)kF₁, σ_γ = F₂/2, with the scattering rate κ̇ = a n_e σ_T. All are carried as
// they are: no tight coupling, no streaming approximation. Before recombination, when light scatters thousands of
// times in a wave's period, the equations are stiff and are taken by Radau's implicit method (calx), later by
// DOP853. The hierarchies end by MB95's eq. (65), F_{L+1} = (2L + 1)F_L/(kη) − F_{L−1}. They begin when the wave is
// far longer than the horizon, with the growing adiabatic solution (MB95 96) of unit comoving curvature.
//
// What light carries to us is written with the potentials of the Newtonian gauge, taken from the synchronous ones
// by α = (ḣ + 6η̇)/(2k²):
//
//   φ = η − Hα,  ψ = φ − 12πGa²(ρ + P)σ/k²,  α̇ = ψ − Hα,  φ̇ = 4πGa²(ρ + P)θ_N/k² − Hψ,               (MB95 18, 23)
//
// with θ_N = θ + αk². The line of sight then gives, for a temperature multipole today (Seljak and Zaldarriaga
// 1996, ApJ 469, 437; here in the Newtonian form with x = k(η₀ − η)),
//
//   Θ_ℓ = ∫dη { [g(δ_γ/4 + α̇) + e^{−κ}(φ̇ + ψ̇)] j_ℓ(x) + g(θ_b/k + kα) j_ℓ′(x) + (gΠ/16)(3j_ℓ″ + j_ℓ)(x) },        (1)
//   E_ℓ = √((ℓ+2)!/(ℓ−2)!) ∫dη (3gΠ/16) j_ℓ(x)/x²,   Π = F₂ + G₀ + G₂,                                       (2)
//
// g = κ̇e^{−κ} being the visibility. φ̇ and ψ̇ are found without differences, from the equations themselves.
//
// A dark energy that is not a constant moves too. It is described by the parametrised post-Friedmann scheme (Hu 2008,
// PRD 77, 103524; Fang, Hu and Lewis 2008, PRD 78, 087303), which needs only w(a), whether or not it crosses −1:
// beyond the horizon it moves with the matter, within it it stays smooth and at rest in the Newtonian frame. One
// more quantity Γ is carried, with x = d/d ln a, c = 0.4k/H, T meaning all but the dark energy and
// s = 4πGa²ρ_e(1 + w)(θ_T/k² + α)/H,
//
//   (1 + c²)(xΓ + Γ + c²Γ) = s,   4πGa²δρ_e = −k²Γ − 3H·4πGa²(ρ_e + P_e)θ_e/k²,                              (3)
//   4πGa²(ρ_e + P_e)(θ_e − θ_T)/k² · (1 + 12πGa²(ρ_T + P_T)/k²) = −H(s − xΓ − Γ).                              (4)
//
// Even where it is perfectly smooth its momentum in the cold matter's frame, −(ρ_e + P_e)αk², may not be left out:
// without it matter's growth comes out wrong at every scale, by several per cent where w is far from −1.
//
// Left out: curvature of space (refused).
//
// Units: Mpc, with c = 1; k in 1/Mpc.
//
// Checks: tests/check_perturbations.cpp.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>
#include <vector>

#include <astronomy/cosmology/recombination.hpp>
#include <calx/integrators/dop853.hpp>
#include <calx/integrators/radau.hpp>
#include <calx/linalg/dense.hpp>
#include <calx/quadrature/gauss.hpp>

namespace astronomy::cosmology {

// What the waves move in, tabulated in ln a: the conformal Hubble rate, time, scattering and the baryons' sound.
class Medium {
 public:
  struct At {
    double H = 0;        // aH, 1/Mpc
    double eta = 0;      // conformal time, Mpc
    double scatter = 0;  // κ̇ = a n_e σ_T, 1/Mpc
    double depth = 0;    // κ, from today
    double sound = 0;    // the baryons' c_s²/c²
  };

  explicit Medium(std::shared_ptr<const Recombination> r) : recombination_(std::move(r)) {
    const Contents& c = recombination_->contents();
    if (c.curvature != 0) throw std::domain_error("cosmology::Medium: waves in a curved space are not carried");
    const auto& u = recombination_->expansion();
    const double H0 = u.hubble_today() * megaparsec / physis::units::si::speed_of_light, H2 = H0 * H0;
    using F = Fluid;
    const auto omega = [&](F f) { return u.fluids()[static_cast<std::size_t>(f)].omega; };
    baryons = H2 * omega(F::baryons);
    dark = H2 * omega(F::dark_energy);
    w0 = c.w0;
    wa = c.wa;
    cold = H2 * omega(F::cold_matter);
    light = H2 * omega(F::light);
    neutrinos = H2 * omega(F::neutrinos);
    if (heavy_neutrinos(c)) {
      mass_ratio = neutrino_mass_ratio(c);
      heavy = H2 * c.massive * massless_neutrino_density_parameter(c) / (c.h * c.h);
    }
    const int n = static_cast<int>(std::lround(-first / spacing));
    table_.resize(n + 1);
    // conformal time and optical depth by the trapezium's fourth-order cousin: each step by Simpson's rule
    const auto rate = [&](double l) { const double a = std::exp(l); return H0 * a * u.expansion(a); };
    table_[0].eta = 1 / rate(first);  // in the age of light η = 1/H
    const double cut = std::log(1 / (1 + 9999.0));
    const auto scatter = [&](double l) {
      const double z = std::expm1(-l);
      // above 10⁴ everything is ionised
      return (l <= cut ? (1 + 2 * recombination_->helium_fraction()) * recombination_->hydrogen_today() * (1 + z) * (1 + z) * thomson_cross_section * megaparsec : recombination_->opacity(z));
    };
    for (int i = 0; i <= n; i++) {
      const double l = first + i * spacing, a = std::exp(l);
      At& t = table_[i];
      t.H = rate(l);
      t.scatter = scatter(l);
      if (i) {
        const double m = l - spacing / 2;
        t.eta = table_[i - 1].eta + spacing / 6 * (1 / table_[i - 1].H + 4 / rate(m) + 1 / t.H);
      }
      const double z = 1 / a - 1, T = l <= cut ? c.temperature / a : recombination_->gas_temperature(z);
      const double xe = l <= cut ? 1 + 2 * recombination_->helium_fraction() : recombination_->electrons(z);
      const double h = 1e-3, slope = l <= cut || l > -2 * h ? (l <= cut ? -1.0 : -2.0) : (std::log(recombination_->gas_temperature(std::expm1(-l - h))) - std::log(recombination_->gas_temperature(std::expm1(-l + h)))) / (2 * h);
      // nuclei and electrons for each hydrogen, over their mass
      const double f = recombination_->helium_fraction(), per = (1 + f + xe) / (hydrogen_mass * (1 + helium_hydrogen_mass_ratio * f));
      t.sound = physis::units::si::boltzmann * T * per / (physis::units::si::speed_of_light * physis::units::si::speed_of_light) * (1 - slope / 3);
    }
    table_[n].depth = 0;
    for (int i = n - 1; i >= 0; i--) {
      const double m = first + (i + 0.5) * spacing;
      table_[i].depth = table_[i + 1].depth + spacing / 6 * (table_[i].scatter / table_[i].H + 4 * scatter(m) / rate(m) + table_[i + 1].scatter / table_[i + 1].H);
    }
    today_ = table_[n].eta;
  }

  const Recombination& recombination() const { return *recombination_; }
  double today() const { return today_; }              // η₀, Mpc
  static constexpr double first = -25;                 // ln a where the table begins

  // by four points of the table, cubically
  At at(double l) const {
    const double u = (l - first) / spacing;
    if (!(u >= 0) || u > static_cast<double>(table_.size() - 1) + 1e-9) throw std::out_of_range("cosmology::Medium: outside the table");
    const std::size_t last = table_.size() - 1;
    const std::size_t i = std::min(std::max<std::size_t>(static_cast<std::size_t>(u), 1), last - 2);
    const double t = u - static_cast<double>(i);
    const double w0 = -t * (t - 1) * (t - 2) / 6, w1 = (t + 1) * (t - 1) * (t - 2) / 2, w2 = -(t + 1) * t * (t - 2) / 2, w3 = (t + 1) * t * (t - 1) / 6;
    const At &a = table_[i - 1], &b = table_[i], &c = table_[i + 1], &d = table_[i + 2];
    const auto mix = [&](double At::*m) { return w0 * a.*m + w1 * b.*m + w2 * c.*m + w3 * d.*m; };
    return {mix(&At::H), mix(&At::eta), mix(&At::scatter), mix(&At::depth), mix(&At::sound)};
  }
  // ln a at a conformal time
  double log_scale(double eta) const {
    std::size_t lo = 0, hi = table_.size() - 1;
    if (!(eta >= table_[lo].eta) || eta > table_[hi].eta * (1 + 1e-12)) throw std::out_of_range("cosmology::Medium: a time outside the table");
    while (hi - lo > 1) { const std::size_t m = (lo + hi) / 2; (table_[m].eta <= eta ? lo : hi) = m; }
    double l = first + spacing * static_cast<double>(lo);
    for (int i = 0; i < 6; i++) { const At t = at(std::min(std::max(l, first), 0.0)); const double d = (eta - t.eta) * t.H; l += d; if (std::fabs(d) < 1e-14) break; }
    return std::min(std::max(l, first), 0.0);
  }

  // 8πGa²ρ/3 = these over a (matter) or a² (light), 1/Mpc²; `heavy` is the massive neutrinos' as if without mass
  double baryons = 0, cold = 0, light = 0, neutrinos = 0, heavy = 0, mass_ratio = 0;
  // the dark energy's 8πGa²(ρ + P)/3; nought for a constant
  double dark_inertia(double a) const {
    const double w = 1 + w0 + wa * (1 - a);
    return w == 0 ? 0.0 : dark * w * a * a * std::pow(a, -3 * (1 + w0 + wa)) * std::exp(-3 * wa * (1 - a));
  }

 private:
  static constexpr double spacing = 1e-3;
  std::shared_ptr<const Recombination> recombination_;
  std::vector<At> table_;
  double today_ = 0, dark = 0, w0 = -1, wa = 0;
};

struct WaveOptions {
  double relative = 1e-6;
  double stiff_until = 30;  // the scattering rate (1/Mpc) below which the explicit method takes over
};

// What a wave of one k looks like at an instant.
struct Wave {
  double a = 0, eta = 0;
  double monopole = 0, doppler = 0, quadrupole = 0;  // the three sources of (1): the factors of j, j′ and 3j″ + j
  double sachs_wolfe_late = 0;                        // the part e^{−κ}(φ̇ + ψ̇) of `monopole`
  double polarisation = 0;                            // 3gΠ/16
  double phi = 0, psi = 0;                            // the potentials
  double cold = 0, baryons = 0;                       // contrasts in the cold matter's frame
  double gathering = 0, matter = 0;                   // of those two together; and with the massive neutrinos
  double light = 0, light_velocity = 0;               // δ_γ and θ_γ there
  double curvature = 0;                               // η, for checks
};

// The equations, carrying so many multipoles of light's intensity, its polarisation, the light neutrinos and the
// massive ones at Q momenta. `Waves` below is what the spectra need; more serve to check it.
template <int LG_, int LP_, int LN_, int LH_, int Q_>
class WavesOf {
 public:
  static constexpr int LG = LG_, LP = LP_, LN = LN_, LH = LH_, Q = Q_;
  static constexpr std::size_t size = 5 + (LG + 1) + (LP + 1) + (LN + 1) + Q * (LH + 1);
  using State = calx::integrators::Vec<size>;

  using Options = WaveOptions;

  explicit WavesOf(std::shared_ptr<const Medium> m) : WavesOf(std::move(m), Options{}) {}
  WavesOf(std::shared_ptr<const Medium> m, const Options& o) : m_(std::move(m)), o_(o) {
    // q² f₀(q) dq over the nodes of Laguerre's rule for q^2 e^{-q}
    const auto rule = calx::quadrature::gauss_laguerre(Q, 2.0);
    double sum = 0;
    for (int i = 0; i < Q; i++) { q_[i] = rule.x[i]; w_[i] = rule.w[i] / (1 + std::exp(-rule.x[i])); slope_[i] = -q_[i] / (1 + std::exp(-q_[i])); sum += w_[i] * q_[i]; }
    for (double& v : w_) v /= sum;  // so that Σ w q = 1: the energy of a massless one
  }

  const Medium& medium() const { return *m_; }

  // Light's multipoles F_ℓ in a state: the temperature's are F_ℓ/4.
  static double light(const State& y, int l) { return y[G0 + static_cast<std::size_t>(l)]; }

  // The wave of wavenumber k (1/Mpc) at the conformal times asked for (Mpc, increasing); `end` takes the state at
  // the last.
  std::vector<Wave> follow(double k, const std::vector<double>& times, State* end = nullptr) const {
    if (!(k > 0)) throw std::domain_error("cosmology::Waves: a wavenumber is positive");
    std::vector<Wave> out;
    out.reserve(times.size());
    const auto field = [&](double l, const State& y, State& d) { rates(k, l, y, d); };
    // begin with the wave a thousand horizons long, and where matter weighs less than 10⁻⁴ of light: the starting
    // solution knows of no matter, and the curvature it stands for is off by that much
    const double begin = std::max(Medium::first + 0.01, std::min(m_->log_scale(std::min(1e-3 / k, 0.5)), std::log(2e-8)));
    State y = start(k, begin);
    double l = begin;
    // the stiff part: to where scattering is slow enough, or to the first time asked for
    const double handover = std::min(stiff_end(), times.empty() ? 0.0 : m_->log_scale(times.front()) - 1e-9);
    std::size_t next = 0;
    if (handover > l) {
      calx::integrators::RadauOptions ro;
      ro.relative = o_.relative;
      ro.absolute = 1e-3 * o_.relative;
      ro.first_step = 1e-2;
      std::vector<double> v(y.begin(), y.end());
      State in, dn;
      const auto f = [&](double t, const std::vector<double>& a, std::vector<double>& d) { std::copy(a.begin(), a.end(), in.begin()); field(t, in, dn); std::copy(dn.begin(), dn.end(), d.begin()); };
      const auto jacobian = [&](double t, const std::vector<double>&, calx::linalg::Matrix& J) {
        State e{}, c;
        const Terms b = terms(k, t);
        for (std::size_t j = 0; j < size; j++) { e[j] = 1; linear(b, e, c); for (std::size_t i = 0; i < size; i++) J(i, j) = c[i]; e[j] = 0; }
      };
      const auto r = calx::integrators::radau(f, jacobian, l, v, handover, ro, [](const calx::integrators::RadauStep&) { return true; });
      std::copy(r.y.begin(), r.y.end(), y.begin());
      l = handover;
    }
    calx::integrators::Dop853Options po;
    po.relative = o_.relative;
    po.absolute = 1e-3 * o_.relative;
    std::vector<double> at(times.size());
    for (std::size_t i = 0; i < times.size(); i++) at[i] = m_->log_scale(times[i]);
    if (next < at.size())
      calx::integrators::dop853<size>(field, l, y, at.back(), po, [&](const auto& step) {
        while (next < at.size() && at[next] <= step.t1 + 1e-13) {
          const State here = at[next] >= step.t1 ? step.x1 : step.at(at[next]);
          out.push_back(look(k, at[next], here));
          if (end && next + 1 == at.size()) *end = here;
          next++;
        }
        return next < at.size();
      });
    if (next < at.size()) throw std::runtime_error("cosmology::Waves: a time was not reached");
    return out;
  }

 private:
  std::shared_ptr<const Medium> m_;
  Options o_;
  std::array<double, Q> q_{}, w_{}, slope_{};

  static constexpr std::size_t D0 = 4, G0 = 5, P0 = G0 + LG + 1, N0 = P0 + LP + 1, H0 = N0 + LN + 1;
  static constexpr std::size_t heavy(int q, int l) { return H0 + static_cast<std::size_t>(q) * (LH + 1) + static_cast<std::size_t>(l); }

  double stiff_end() const {
    double lo = std::log(1e-6), hi = std::log(1e-3);
    if (m_->at(lo).scatter < o_.stiff_until) return lo;
    while (hi - lo > 1e-6) { const double mid = 0.5 * (lo + hi); (m_->at(mid).scatter > o_.stiff_until ? lo : hi) = mid; }
    return lo;
  }

  // What the equations need of an instant.
  struct Terms {
    double k = 0, a = 0, H = 0, eta = 0, scatter = 0, sound = 0;
    double gl = 0, gn = 0, gb = 0, gc = 0, gh = 0;  // 8πGa²ρ/3 of each
    double gd = 0;                                   // 8πGa²(ρ + P)/3 of the dark energy
    std::array<double, Q> energy{};                  // ε = √(q² + a²y²)
  };
  Terms terms(double k, double l) const {
    Terms t;
    const auto m = m_->at(l);
    t.k = k; t.a = std::exp(l); t.H = m.H; t.eta = m.eta; t.scatter = m.scatter; t.sound = m.sound;
    const double i = 1 / t.a;
    t.gl = m_->light * i * i; t.gn = m_->neutrinos * i * i; t.gb = m_->baryons * i; t.gc = m_->cold * i; t.gh = m_->heavy * i * i; t.gd = m_->dark_inertia(t.a);
    if (t.gh > 0) for (int j = 0; j < Q; j++) { const double y = t.a * m_->mass_ratio; t.energy[j] = std::sqrt(q_[j] * q_[j] + y * y); }
    return t;
  }

  // the sums over all that gravitates
  struct Sources {
    double density = 0, flux = 0, shear = 0, inertia = 0;  // 8πGa²/3 × δρ, (ρ+P)θ, (ρ+P)σ, ρ + P
    double dark_rate = 0;                                  // dΓ/d ln a of (3)
  };
  Sources sources(const Terms& t, const State& y) const {
    Sources s;
    const double third = 4.0 / 3;
    s.density = t.gl * y[G0] + t.gn * y[N0] + t.gb * y[2] + t.gc * y[1];
    s.flux = t.k * (t.gl * y[G0 + 1] + t.gn * y[N0 + 1]) + t.gb * y[3];  // (4/3)θ = kF₁
    s.shear = 0.5 * third * (t.gl * y[G0 + 2] + t.gn * y[N0 + 2]);
    s.inertia = third * (t.gl + t.gn) + t.gb + t.gc;
    if (t.gh > 0)
      for (int j = 0; j < Q; j++) {
        const double e = t.energy[j], w = t.gh * w_[j];
        s.density += w * e * y[heavy(j, 0)];
        s.flux += w * q_[j] * t.k * y[heavy(j, 1)];
        s.shear += w * 2.0 / 3 * q_[j] * q_[j] / e * y[heavy(j, 2)];
        s.inertia += w * (e + q_[j] * q_[j] / (3 * e));
      }
    if (t.gd != 0) {
      const double k2 = t.k * t.k, H = t.H, c2 = 0.16 * k2 / (H * H), still = 1 + c2;
      const double moving = s.flux / (k2 * s.inertia);                                            // θ_T/k²
      const double smooth = (y[0] + 1.5 * (s.density + 3 * H * s.flux / k2) / k2) / H, u = 1.5 * t.gd / H;  // α were Γ nought
      // far within the horizon Γ only follows, as s/(1 + c²)², and would make the equations stiff
      const bool follows = c2 > 30;
      const double gamma = follows ? u * (moving + smooth) / (still * still + u / H) : y[D0];
      const double source = u * (moving + smooth - gamma / H);
      s.dark_rate = follows ? 0.0 : source / still - gamma * still;
      const double relative = -H * (source - s.dark_rate - gamma) / (1 + 4.5 * s.inertia / k2);  // the left of (4) before its factor
      const double flux = t.gd * moving * k2 + relative * k2 / 1.5;
      s.density += -k2 * gamma / 1.5 - 3 * H * flux / k2;
      s.flux += flux;
      s.inertia += t.gd;
    }
    return s;
  }

  void rates(double k, double l, const State& y, State& d) const { linear(terms(k, l), y, d); }

  // dy/d ln a = (dy/dη)/H, linear in y.
  void linear(const Terms& t, const State& y, State& d) const {
    const double k = t.k, H = t.H, r = 1 / H;
    const Sources s = sources(t, y);
    const double eta_dot = 1.5 * s.flux / (k * k), h_dot = 2 * r * (k * k * y[0] + 1.5 * s.density);
    d[0] = r * eta_dot;
    d[1] = -0.5 * r * h_dot;
    d[2] = r * (-y[3] - 0.5 * h_dot);
    const double theta_l = 0.75 * k * y[G0 + 1], load = 4 * t.gl / (3 * t.gb);
    d[D0] = s.dark_rate;
    d[3] = r * (-H * y[3] + t.sound * k * k * y[2] + load * t.scatter * (theta_l - y[3]));
    // light
    const double pi = y[G0 + 2] + y[P0] + y[P0 + 2], kd = t.scatter;
    const auto stream = [&](std::size_t b, int L, double speed, double damp) {
      for (int l = 3; l < L; l++) d[b + l] = r * (speed / (2 * l + 1) * (l * y[b + l - 1] - (l + 1) * y[b + l + 1]) - damp * y[b + l]);
      d[b + L] = r * (speed * y[b + L - 1] - ((L + 1) / t.eta + damp) * y[b + L]);
    };
    d[G0] = r * (-k * y[G0 + 1] - 2.0 / 3 * h_dot);
    d[G0 + 1] = r * (k / 3 * (y[G0] - 2 * y[G0 + 2]) + kd * (4 * y[3] / (3 * k) - y[G0 + 1]));
    d[G0 + 2] = r * (k / 5 * (2 * y[G0 + 1] - 3 * y[G0 + 3]) + 4.0 / 15 * h_dot + 8.0 / 5 * eta_dot - kd * (y[G0 + 2] - 0.1 * pi));
    stream(G0, LG, k, kd);
    d[P0] = r * (-k * y[P0 + 1] - kd * (y[P0] - 0.5 * pi));
    d[P0 + 1] = r * (k / 3 * (y[P0] - 2 * y[P0 + 2]) - kd * y[P0 + 1]);
    d[P0 + 2] = r * (k / 5 * (2 * y[P0 + 1] - 3 * y[P0 + 3]) - kd * (y[P0 + 2] - 0.1 * pi));
    stream(P0, LP, k, kd);
    // neutrinos
    d[N0] = r * (-k * y[N0 + 1] - 2.0 / 3 * h_dot);
    d[N0 + 1] = r * k / 3 * (y[N0] - 2 * y[N0 + 2]);
    d[N0 + 2] = r * (k / 5 * (2 * y[N0 + 1] - 3 * y[N0 + 3]) + 4.0 / 15 * h_dot + 8.0 / 5 * eta_dot);
    stream(N0, LN, k, 0);
    if (t.gh > 0) {
      for (int j = 0; j < Q; j++) {
        const std::size_t b = heavy(j, 0);
        const double v = k * q_[j] / t.energy[j];
        d[b] = r * (-v * y[b + 1] + h_dot / 6 * slope_[j]);
        d[b + 1] = r * v / 3 * (y[b] - 2 * y[b + 2]);
        d[b + 2] = r * (v / 5 * (2 * y[b + 1] - 3 * y[b + 3]) - (h_dot / 15 + 2.0 / 5 * eta_dot) * slope_[j]);
        // the last by Ψ_{L+1} = (2L+1)ε/(qkη) Ψ_L − Ψ_{L−1} (MB95 58)
        stream(b, LH, v, 0);
      }
    } else {
      for (std::size_t i = H0; i < size; i++) d[i] = 0;
    }
  }

  // The growing adiabatic solution for unit comoving curvature (MB95 96, their C = 1/2).
  State start(double k, double l) const {
    const Terms t = terms(k, l);
    const double R = (t.gn + t.gh) / (t.gl + t.gn + t.gh), x = k * t.eta, x2 = x * x, C = 0.5;
    State y{};
    y[0] = 2 * C - C * (5 + 4 * R) / (6 * (15 + 4 * R)) * x2;
    const double dl = -2 * C / 3 * x2, tl = -C / 18 * k * x * x2, tn = (23 + 4 * R) / (15 + 4 * R) * tl, sn = 4 * C / (3 * (15 + 4 * R)) * x2;
    y[1] = y[2] = 0.75 * dl;
    y[3] = tl;
    y[G0] = dl;
    y[G0 + 1] = 4 * tl / (3 * k);
    y[N0] = dl;
    y[N0 + 1] = 4 * tn / (3 * k);
    y[N0 + 2] = 2 * sn;
    if (t.gh > 0)
      for (int j = 0; j < Q; j++) {
        y[heavy(j, 0)] = -0.25 * dl * slope_[j];
        y[heavy(j, 1)] = -t.energy[j] / (3 * q_[j] * k) * tn * slope_[j];
        y[heavy(j, 2)] = -0.5 * sn * slope_[j];
      }
    return y;
  }

  Wave look(double k, double l, const State& y) const {
    const Terms t = terms(k, l);
    const auto m = m_->at(l);
    State d;
    linear(t, y, d);
    const Sources s = sources(t, y);
    const double H = t.H, k2 = k * k;
    const double eta_dot = 1.5 * s.flux / k2, h_dot = 2 / H * (k2 * y[0] + 1.5 * s.density), alpha = (h_dot + 6 * eta_dot) / (2 * k2);
    Wave w;
    w.a = t.a;
    w.eta = t.eta;
    w.phi = y[0] - H * alpha;
    const double stress = 4.5 * s.shear / k2;
    w.psi = w.phi - stress;
    const double alpha_dot = w.psi - H * alpha;
    const double phi_dot = 1.5 * (s.flux + alpha * k2 * s.inertia) / k2 - H * w.psi;
    // d/dη of the shear: a²ρ of light falls as a⁻², and σ̇ is H dσ/d ln a
    double shear_dot = 2.0 / 3 * (t.gl * (H * d[G0 + 2] - 2 * H * y[G0 + 2]) + t.gn * (H * d[N0 + 2] - 2 * H * y[N0 + 2]));
    double heavy_density = 0, heavy_contrast = 0;
    if (t.gh > 0)
      for (int j = 0; j < Q; j++) {
        const double e = t.energy[j], g = t.gh * w_[j], q2 = q_[j] * q_[j], e_dot = H * (e * e - q2) / e, p = y[heavy(j, 2)];
        shear_dot += g * 2.0 / 3 * q2 / e * (H * d[heavy(j, 2)] - (2 * H + e_dot / e) * p);
        heavy_density += g * e;
        heavy_contrast += g * e * y[heavy(j, 0)];
      }
    const double psi_dot = phi_dot - 4.5 * shear_dot / k2;
    const double seen = std::exp(-m.depth), g = m.scatter * seen, pi = y[G0 + 2] + y[P0] + y[P0 + 2];
    w.sachs_wolfe_late = seen * (phi_dot + psi_dot);
    w.monopole = g * (0.25 * y[G0] + alpha_dot) + w.sachs_wolfe_late;
    w.doppler = g * (y[3] / k + k * alpha);
    w.quadrupole = g * pi / 16;
    w.polarisation = 3 * g * pi / 16;
    w.cold = y[1];
    w.baryons = y[2];
    const double late = heavy_density > 0 && m_->mass_ratio * t.a > 1 ? 1 : 0;  // the massive neutrinos once they are slow
    w.gathering = (t.gc * y[1] + t.gb * y[2]) / (t.gc + t.gb);
    w.matter = (t.gc * y[1] + t.gb * y[2] + late * heavy_contrast) / (t.gc + t.gb + late * heavy_density);
    w.light = y[G0];
    w.light_velocity = 0.75 * k * y[G0 + 1];
    w.curvature = y[0];
    return w;
  }
};

using Waves = WavesOf<16, 12, 20, 12, 4>;

}  // namespace astronomy::cosmology
