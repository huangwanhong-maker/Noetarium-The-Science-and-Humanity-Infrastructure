// A star's life, from a cloud that shrinks to a helium core wrapped in burning hydrogen: the four equations of its structure, solved together by Henyey's
// method, and its matter changed by the reactions within it and stirred where it boils (Henyey, Forbes and Gould 1964, ApJ 139, 306; Kippenhahn, Weigert
// and Weiss 2012, Stellar Structure and Evolution).
//
// In the mass m within, at each instant,
//
//   ∂r/∂m = 1/(4πr²ρ),  ∂P/∂m = −Gm/(4πr⁴),  ∂L/∂m = ε − T ∂s/∂t,  ∂ln T/∂m = ∇ ∂ln P/∂m,                           (1)
//
// with ∇ what light can carry, ∇_rad = 3κLP/(64πσGmT⁴), or what boiling leaves (physis, mixing_length.hpp) where that exceeds the adiabatic. At the centre
// r = L = 0. Outside lies a grey skin: L = 4πR²σT⁴ and P = (2/3)g/κ + aT⁴/6 where the optical depth is 2/3.
//
// The matter is physis's StellarMatter, its opacity Opacity's, its burning the network of nuclear/ with the charges' screening. The nuclei that live for
// less than a year or so (d, ⁷Li, ⁷Be, ⁸B, ¹³N, ¹⁵O, ¹⁷F) are put in their balance wherever the structure asks for ε; all are carried by the burning.
//
// A step of Δt: first the burning, by Euler's implicit rule in eight parts, at the ρ and T of the step's beginning, a boiling region as one with its rates
// averaged; then the structure with the new matter, every point's ln r, ln ρ, ln T and L at once by Newton's method, the derivatives by differences at each
// point and the system by its band; s at the step's beginning is taken with the new matter, so that what is counted is heat and not the mixing of kinds.
//
// Left out: rotation, the settling of helium, mass lost to wind, boiling beyond its edge, neutrinos of the hot dense plasma, and opacities of matter rich in
// carbon: a star may be followed until its helium lights. Its skin has no molecules of hydrogen: not below some 0.5 solar masses.
//
// Units: SI; the age in years.
//
// Checks: tests/check_evolution.cpp.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <memory>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <vector>

#include <astronomy/nuclear/network.hpp>
#include <astronomy/stars/opacity.hpp>
#include <astronomy/stars/solar.hpp>
#include <calx/linalg/band.hpp>
#include <calx/linalg/dense.hpp>
#include <calx/scheduler/parallel_for.hpp>
#include <calx/solvers/roots.hpp>
#include <physis/continuum/mixing_length.hpp>
#include <physis/thermodynamics/stellar_matter.hpp>

namespace astronomy::stars {

inline constexpr double julian_year = 31557600;  // s

struct StarOptions {
  double mass = 1;             // solar masses
  double hydrogen = 0.71;      // X at birth
  double metals = 0.017;       // Z
  double mixing = 1.9;         // α, l = αH_P
  double start = 1.5e6;        // K, at the centre, when it is taken up
  double fineness = 1;         // of the mesh: a half asks for twice the points
  double step = 1;             // of time: the same
};

class Star {
 public:
  struct Point {
    double lnr = 0, lnrho = 0, lnT = 0, L = 0;  // SI, L in units of the Sun's
    std::vector<double> y;                     // nuclei for a baryon
    // what follows from them
    double m = 0, P = 0, opacity = 0, cp = 0, gradient = 0, adiabatic = 0, radiative = 0, burning = 0, gamma1 = 0, hydrogen = 0, helium = 0;
    bool boiling = false;
  };

  Star(const StarOptions& o, std::shared_ptr<const Opacity> opacity, calx::scheduler::ThreadPool& pool)
      : o_(o), opacity_(std::move(opacity)), pool_(&pool), net_({"p", "d", "he3", "he4", "li7", "be7", "b8", "c12", "c13", "n13", "n14", "n15", "o15", "o16", "o17", "f17"}), M_(o.mass * solar_mass) {
    if (!opacity_ || !(std::fabs(opacity_->metals() - o.metals) <= 1e-12)) throw std::invalid_argument("Star: an opacity of the star's own metals");
    if (!(o.hydrogen > 0 && o.metals >= 0 && o.hydrogen + o.metals + 3e-5 <= 1))
      throw std::invalid_argument("Star: invalid initial composition");
    for (double x : {M_, o.start, o.mixing, o.step, o.fineness})
      if (!(x > 0 && std::isfinite(x))) throw std::invalid_argument("Star: need finite positive mass, temperature, mixing length and step scales");
    for (const auto n : {"d", "li7", "be7", "b8", "n13", "o15", "f17"}) quick_.push_back(net_.index(n));
    // Grevesse and Sauval's shares of the metals' mass; the rest, which the network does not burn, is counted with the oxygen's fellows
    birth_.assign(net_.size(), 0.0);
    const auto set = [&](std::string_view n, double mass) { birth_[net_.index(n)] = mass / net_.species(net_.index(n)).A; };
    set("p", o.hydrogen); set("he4", 1 - o.hydrogen - o.metals - 3e-5); set("he3", 3e-5);
    set("c12", 0.1716 * o.metals); set("c13", 0.0021 * o.metals); set("n14", 0.0503 * o.metals); set("n15", 0.0002 * o.metals); set("o16", 0.4671 * o.metals); set("o17", 0.0002 * o.metals);
    inert_ = 0.3085 * o.metals;  // neon to iron
    begin();
  }

  const StarOptions& initial_options() const { return o_; }
  double age() const { return age_; }  // years
  const std::vector<Point>& points() const { return p_; }
  const std::vector<double>& between() const { return dm_; }  // kg between a point and the next
  double radius() const { return std::exp(p_.back().lnr) / solar_radius; }
  double luminosity() const { return p_.back().L; }
  double effective_temperature() const { return std::exp(p_.back().lnT); }
  double central(std::string_view n) const { const auto i = net_.index(n); return p_.front().y[i] * net_.species(i).A; }  // by mass
  double surface(std::string_view n) const { const auto i = net_.index(n); return p_.back().y[i] * net_.species(i).A; }
  const nuclear::Network& network() const { return net_; }
  int rounds() const { return rounds_; }
  double last_step() const { return dt_ / julian_year; }  // of time, years

  // Where the deep mantle's boiling ends and how much of the star it holds: the innermost edge of the region that reaches the surface.
  struct Envelope { double radius = 0, mass = 0; };  // of the star's
  Envelope envelope() const {
    std::size_t k = p_.size() - 1;
    while (k > 0 && !p_[k].boiling) k--;  // the skin may be still
    if (!p_[k].boiling) return {1, 0};
    while (k > 0 && p_[k - 1].boiling) k--;
    if (k == 0) return {0, 1};
    const double a = p_[k - 1].radiative - p_[k - 1].adiabatic, b = p_[k].radiative - p_[k].adiabatic, w = a / (a - b);
    return {std::exp(p_[k - 1].lnr + w * (p_[k].lnr - p_[k - 1].lnr) - p_.back().lnr), 1 - (p_[k - 1].m + w * (p_[k].m - p_[k - 1].m)) / M_};
  }
  // Neutrinos that leave the star in a second, by the reaction that makes them: "pp", "be7", "b8", "n13", "o15", "f17".
  double neutrinos(std::string_view which) const {
    double all = 0;
    for (std::size_t k = 0; k < p_.size(); k++) {
      const double T = std::exp(p_[k].lnT);
      if (T < coldest_) continue;
      auto y = p_[k].y;
      const auto r = rates(y, std::exp(p_[k].lnrho), T);
      settle(r, y);
      const auto n = net_.runs(r, y);
      for (std::size_t i = 0; i < n.size(); i++) {
        const auto& x = net_.reaction(i);
        if (x.kind == nuclear::Kind::strong) continue;
        const bool pp = x.in.size() == 2 && x.in[0] == "p" && x.in[1] == "p";
        if (which == "pp" ? pp : !pp && x.in[0] == which) all += n[i] * weight(k) / physis::thermodynamics::codata2018::atomic_mass_constant;
      }
    }
    return all;
  }

  // One step of time, as long as the changes allow and no longer than to the age `until`.
  void advance(double until = 1e99) {
    if (!(until > age_)) throw std::invalid_argument("Star: the next age must be in the future");
    for (int tries = 0; tries < 12; tries++) {
      const double dt = std::min(next_, (until - age_) * julian_year);
      const auto kept = p_;
      const auto keep_age = age_;
      mix();
      burn(dt);
      if (relax(dt)) {
        dt_ = dt;
        age_ = until - age_ <= dt / julian_year * (1 + 1e-12) ? until : age_ + dt / julian_year;
        const double large = change(kept);
        next_ = dt * std::clamp(1 / std::max(large, 1e-3), 0.4, 1.5);
        remesh();
        return;
      }
      p_ = kept; age_ = keep_age;
      derive();
      next_ = dt / 4;
    }
    throw std::runtime_error("Star: no step of time is short enough");
  }
  // Until `stop` says so or the age is reached.
  void evolve(double until, const std::function<bool(const Star&)>& stop = {}, int most = 5000) {
    for (int i = 0; i < most && age_ < until * (1 - 1e-13); i++) { advance(until); if (stop && stop(*this)) return; }
  }

 private:
  struct Micro { double lnP = 0, rho = 0, T = 0, P = 0, cp = 0, delta = 0, adiabatic = 0, opacity = 0, burning = 0, entropy = 0, gamma1 = 0; };
  static constexpr double coldest_ = 2.5e6;  // K: below it nothing burns that matters
  static constexpr double G_ = 6.67430e-11;

  physis::thermodynamics::Mixture blend(const std::vector<double>& y) const {
    physis::thermodynamics::Mixture m;
    m.hydrogen = y[0] + y[1]; m.helium = y[2] + y[3];
    double mass = 0;
    for (std::size_t i = 4; i < y.size(); i++) { const double z = net_.species(i).Z; m.heavy += y[i]; m.heavy_electrons += z * y[i]; m.heavy_squares += z * z * y[i]; mass += net_.species(i).A * y[i]; }
    const double n = inert_ / 32; m.heavy += n; m.heavy_electrons += 16 * n; m.heavy_squares += 300 * n; mass += inert_;
    if (m.heavy > 0) m.heavy_weight = mass / m.heavy;
    return m;
  }
  nuclear::Rates rates(const std::vector<double>& y, double rho, double T) const { return net_.rates({.temperature = T, .density = rho, .screened = true}, y); }
  // The short-lived nuclei in balance with the rest.
  void settle(const nuclear::Rates& r, std::vector<double>& y) const {
    const std::size_t n = quick_.size();
    for (int round = 0; round < 6; round++) {
      std::vector<double> d(net_.size(), 0.0);
      net_.change(r, y, d);
      calx::linalg::Matrix J(net_.size()), A(n);
      net_.jacobian(r, y, J);
      std::vector<double> b(n);
      for (std::size_t i = 0; i < n; i++) { b[i] = -d[quick_[i]]; for (std::size_t j = 0; j < n; j++) A(i, j) = J(quick_[i], quick_[j]); }
      b = calx::linalg::solve(std::move(A), std::move(b));
      double moved = 0;
      for (std::size_t i = 0; i < n; i++) { double& v = y[quick_[i]]; const double next = std::max(0.0, v + b[i]); moved = std::max(moved, std::fabs(next - v) / (next + 1e-30)); v = next; }
      if (moved < 1e-8) break;
    }
  }
  Micro micro(double lnrho, double lnT, const std::vector<double>& y, const physis::thermodynamics::Mixture& m) const {
    const double rho = std::exp(lnrho), T = std::exp(lnT);
    const auto q = physis::thermodynamics::stellar_matter(m, rho, T);
    Micro u{std::log(q.pressure), rho, T, q.pressure, q.cp, q.expansion, q.adiabatic_gradient, (*opacity_)(m, y[0] * net_.species(0).A, rho, T), 0, q.entropy, q.gamma1};
    if (T > coldest_) { auto x = y; const auto r = rates(x, rho, T); settle(r, x); u.burning = net_.release(r, x).heat; }
    return u;
  }
  double radiative(const Micro& u, double L, double m) const { return 3 * u.opacity * L * solar_luminosity * u.P / (64 * std::numbers::pi * physis::radiation::stefan_boltzmann * G_ * m * std::pow(u.T, 4)); }
  double slope(const Micro& u, double lnr, double L, double m) const {
    const double rad = radiative(u, L, m);
    if (rad <= u.adiabatic) return rad;
    const double g = G_ * m * std::exp(-2 * lnr), H = u.P / (u.rho * g);
    return physis::continuum::mixing_length(rad, u.adiabatic, physis::continuum::leakiness(u.T, u.rho, u.cp, u.opacity, u.delta, g, H, o_.mixing * H)).gradient;
  }
  double weight(std::size_t k) const { return (k ? 0.5 * dm_[k - 1] : m0_) + (k + 1 < p_.size() ? 0.5 * dm_[k] : 0); }
  template <class F> void each(F&& f) const {
    calx::scheduler::parallel_for(*pool_, p_.size(), 8, [&](std::size_t a, std::size_t b, std::size_t) { for (std::size_t k = a; k < b; k++) f(k); });
  }
  void masses() { double m = m0_; for (std::size_t k = 0; k < p_.size(); k++) { p_[k].m = m; if (k < dm_.size()) m += dm_[k]; } }
  void derive() {
    masses();
    each([&](std::size_t k) {
      auto& p = p_[k];
      const auto u = micro(p.lnrho, p.lnT, p.y, blend(p.y));
      p.P = u.P; p.opacity = u.opacity; p.cp = u.cp; p.adiabatic = u.adiabatic; p.radiative = radiative(u, p.L, p.m); p.gradient = slope(u, p.lnr, p.L, p.m); p.burning = u.burning; p.gamma1 = u.gamma1;
      p.boiling = p.radiative > p.adiabatic;
      p.hydrogen = p.y[0] * net_.species(0).A; p.helium = 4 * p.y[3] + 3 * p.y[2];
    });
  }

  // (1) solved from where the points stand: after `dt` seconds, or, when dt is nought, for a star that shrinks evenly, ε = cT.
  bool relax(double dt, double even = 0, double transport = 1) {
    const std::size_t N = p_.size(), n = 4 * N;
    masses();
    std::vector<physis::thermodynamics::Mixture> mix(N);
    std::vector<double> before(N, 0.0);
    each([&](std::size_t k) {
      mix[k] = blend(p_[k].y);
      if (dt > 0) before[k] = physis::thermodynamics::stellar_matter(mix[k], std::exp(p_[k].lnrho), std::exp(p_[k].lnT)).entropy;
    });
    struct Local { std::array<double, 5> q; std::array<std::array<double, 4>, 5> d; double skin, skin_r, skin_rho, skin_T; };  // ln P, 1/ρ, Gm/(4πr⁴P), ε, ∇ and their slopes
    std::vector<Local> at(N);
    double smallest = 1e99;
    int poor = 0;
    for (int round = 0; round < 40; round++) {
      rounds_++;
      each([&](std::size_t k) {
        const auto& p = p_[k];
        constexpr double h = 1e-4;
        const Micro u = micro(p.lnrho, p.lnT, p.y, mix[k]), a = micro(p.lnrho + h, p.lnT, p.y, mix[k]), b = micro(p.lnrho, p.lnT + h, p.y, mix[k]);
        const auto all = [&](const Micro& v, double lnr, double L) {
          const double heat = v.burning + (dt > 0 ? -v.T * (v.entropy - before[k]) / dt : even * v.T);
          const double gradient = std::lerp(v.adiabatic, slope(v, lnr, L, p.m), transport);
          return std::array<double, 5>{v.lnP, 1 / v.rho, G_ * p.m / (4 * std::numbers::pi * v.P) * std::exp(-4 * lnr), heat, gradient};
        };
        Local& l = at[k];
        l.q = all(u, p.lnr, p.L);
        const double hl = 1e-4 * std::max(std::fabs(p.L), 1e-6 * std::fabs(p_.back().L));
        const auto r = all(u, p.lnr + h, p.L), ro = all(a, p.lnr, p.L), t = all(b, p.lnr, p.L), e = all(u, p.lnr, p.L + hl);
        for (std::size_t i = 0; i < 5; i++) l.d[i] = {(r[i] - l.q[i]) / h, (ro[i] - l.q[i]) / h, (t[i] - l.q[i]) / h, (e[i] - l.q[i]) / hl};
        if (k + 1 == N) {
          const auto skin = [&](const Micro& v, double lnr) { return std::log(2.0 / 3 * G_ * p.m * std::exp(-2 * lnr) / v.opacity + 4 * physis::radiation::stefan_boltzmann / physis::units::si::speed_of_light * std::pow(v.T, 4) / 6); };
          l.skin = skin(u, p.lnr); l.skin_r = (skin(u, p.lnr + h) - l.skin) / h; l.skin_rho = (skin(a, p.lnr) - l.skin) / h; l.skin_T = (skin(b, p.lnr) - l.skin) / h;
        }
      });
      calx::linalg::Band A(n, 5, 5);
      std::vector<double> b(n);
      const double scale = std::max(std::fabs(p_.back().L), 1e-4);
      {  // the centre
        const auto& p = p_[0];
        A(0, 0) = 3; A(0, 1) = 1; b[0] = -(3 * p.lnr + p.lnrho - std::log(3 * m0_ / (4 * std::numbers::pi)));
        const double c = m0_ / (solar_luminosity * scale);
        A(1, 3) = 1 / scale;
        for (std::size_t j = 0; j < 3; j++) A(1, j) = -c * at[0].d[3][j];
        b[1] = -(p.L / scale - c * at[0].q[3]);
      }
      double off = std::max(std::fabs(b[0]), std::fabs(b[1]));
      for (std::size_t k = 0; k + 1 < N; k++) {
        const Local &l = at[k], &r = at[k + 1];
        const auto &p = p_[k], &q = p_[k + 1];
        const double dm = dm_[k], s = std::exp(3 * (p.lnr - q.lnr)), v = 3 * dm / (8 * std::numbers::pi) * std::exp(-3 * q.lnr), e = 0.5 * dm / (solar_luminosity * scale), dP = r.q[0] - l.q[0], mean = 0.5 * (l.q[4] + r.q[4]);
        const std::size_t i = 2 + 4 * k, c = 4 * k;
        // 1 − (r/r′)³ = (3/4π)dm⟨1/ρ⟩/r′³, over dm's own size, so that thin shells count as thick ones do
        const double V = v * (l.q[1] + r.q[1]), vol = -std::expm1(3 * (p.lnr - q.lnr));
        A(i, c) = -3 * s / V; A(i, c + 4) = 3 * (s + vol) / V;
        A(i, c + 1) = vol * v * l.q[1] / (V * V); A(i, c + 5) = vol * v * r.q[1] / (V * V);
        b[i] = -(vol / V - 1);
        for (std::size_t j = 0; j < 4; j++) {
          A(i + 1, c + j) += -l.d[0][j] + 0.5 * dm * l.d[2][j]; A(i + 1, c + 4 + j) += r.d[0][j] + 0.5 * dm * r.d[2][j];
          A(i + 2, c + j) += -e * l.d[3][j] - (j == 3 ? 1 / scale : 0); A(i + 2, c + 4 + j) += -e * r.d[3][j] + (j == 3 ? 1 / scale : 0);
          A(i + 3, c + j) += (j == 2 ? -1 : 0) - 0.5 * l.d[4][j] * dP + mean * l.d[0][j]; A(i + 3, c + 4 + j) += (j == 2 ? 1 : 0) - 0.5 * r.d[4][j] * dP - mean * r.d[0][j];
        }
        b[i + 1] = -(dP + 0.5 * dm * (l.q[2] + r.q[2]));
        b[i + 2] = -((q.L - p.L) / scale - e * (l.q[3] + r.q[3]));
        b[i + 3] = -(q.lnT - p.lnT - mean * dP);
        for (std::size_t j = 0; j < 4; j++) off = std::max(off, std::fabs(b[i + j]));
      }
      {  // the skin
        const auto& p = p_.back();
        const Local& l = at.back();
        const std::size_t c = 4 * (N - 1);
        const double L = 4 * std::numbers::pi * physis::radiation::stefan_boltzmann * std::exp(2 * p.lnr + 4 * p.lnT) / solar_luminosity;
        A(n - 2, c) = -2 * L / scale; A(n - 2, c + 2) = -4 * L / scale; A(n - 2, c + 3) = 1 / scale;
        b[n - 2] = -(p.L - L) / scale;
        A(n - 1, c) = -l.skin_r; A(n - 1, c + 1) = l.d[0][1] - l.skin_rho; A(n - 1, c + 2) = l.d[0][2] - l.skin_T;
        b[n - 1] = -(l.q[0] - l.skin);
      }
      b = calx::linalg::band_solve(calx::linalg::band_lu(std::move(A)), b);
      double part = 1, moved = 0;
      for (std::size_t k = 0; k < N; k++) {
        const double r = std::fabs(b[4 * k]), ro = std::fabs(b[4 * k + 1]), t = std::fabs(b[4 * k + 2]), L = std::fabs(b[4 * k + 3]) / scale;
        if (!std::isfinite(r + ro + t + L)) return false;
        part = std::min({part, 0.3 / std::max(ro, 1e-9), 0.1 / std::max(t, 1e-9), 0.1 / std::max(r, 1e-9), 0.5 / std::max(L, 1e-9)});
        moved = std::max({moved, r, ro, t, L});
      }
      if (trace_) trace_(round, off, moved, part);
      for (std::size_t k = 0; k < N; k++) { p_[k].lnr += part * b[4 * k]; p_[k].lnrho += part * b[4 * k + 1]; p_[k].lnT += part * b[4 * k + 2]; p_[k].L += part * b[4 * k + 3]; }
      if (moved < 3e-6) { derive(); return true; }
      if (moved < 0.7 * smallest) { smallest = moved; poor = 0; } else if (++poor > 10) return false;
    }
    return false;
  }

  // Where it boils the matter is one.
  std::vector<std::pair<std::size_t, std::size_t>> regions() const {
    std::vector<std::pair<std::size_t, std::size_t>> out;
    for (std::size_t k = 0; k < p_.size();) {
      std::size_t e = k + 1;
      if (p_[k].boiling) while (e < p_.size() && p_[e].boiling) e++;
      out.push_back({k, e});
      k = e;
    }
    return out;
  }
  void mix() {
    for (const auto& [a, b] : regions()) {
      if (b - a < 2) continue;
      std::vector<double> y(net_.size(), 0.0);
      double all = 0;
      for (std::size_t k = a; k < b; k++) { const double w = weight(k); all += w; for (std::size_t i = 0; i < y.size(); i++) y[i] += w * p_[k].y[i]; }
      for (double& v : y) v /= all;
      for (std::size_t k = a; k < b; k++) p_[k].y = y;
    }
  }
  void burn(double dt) {
    const auto all = regions();
    calx::scheduler::parallel_for(*pool_, all.size(), 4, [&](std::size_t from, std::size_t to, std::size_t) {
      for (std::size_t g = from; g < to; g++) {
        const auto [a, b] = all[g];
        nuclear::Rates r;
        double mass = 0;
        for (std::size_t k = a; k < b; k++) {
          const double w = weight(k), T = std::exp(p_[k].lnT);
          mass += w;
          if (T < coldest_) continue;
          const auto one = rates(p_[k].y, std::exp(p_[k].lnrho), T);
          if (r.on.empty()) { r.on.assign(one.on.size(), 0.0); r.back.assign(one.back.size(), 0.0); }
          for (std::size_t i = 0; i < one.on.size(); i++) { r.on[i] += w * one.on[i]; r.back[i] += w * one.back[i]; }
        }
        if (r.on.empty()) continue;
        for (double& v : r.on) v /= mass;
        for (double& v : r.back) v /= mass;
        auto y = p_[a].y;
        const int parts = 8;
        const std::size_t n = y.size();
        const double h = dt / parts;
        for (int part = 0; part < parts; part++) {
          const auto from_y = y;
          for (int i = 0; i < 25; i++) {
            std::vector<double> d(n, 0.0), c(n);
            net_.change(r, y, d);
            calx::linalg::Matrix J(n), A(n);
            net_.jacobian(r, y, J);
            for (std::size_t u = 0; u < n; u++) { c[u] = from_y[u] + h * d[u] - y[u]; for (std::size_t v = 0; v < n; v++) A(u, v) = (u == v ? 1 : 0) - h * J(u, v); }
            c = calx::linalg::solve(std::move(A), std::move(c));
            double moved = 0;
            for (std::size_t u = 0; u < n; u++) { y[u] = std::max(0.0, y[u] + c[u]); moved = std::max(moved, std::fabs(c[u])); }
            if (moved < 1e-13) break;
          }
        }
        for (std::size_t k = a; k < b; k++) p_[k].y = y;
      }
    });
  }

  // How far the step went, over how far it may go.
  double change(const std::vector<Point>& was) const {
    const double f = 1 / o_.step;
    double c = 0;
    const auto add = [&](double moved, double may) { c = std::max(c, std::fabs(moved) * f / may); };
    add(p_[0].lnT - was[0].lnT, 0.02); add(p_[0].lnrho - was[0].lnrho, 0.06);
    add(p_.back().lnT - was.back().lnT, 0.015); add(std::log(p_.back().L / was.back().L), 0.05); add(p_.back().lnr - was.back().lnr, 0.04);
    for (std::size_t k = 0; k < p_.size(); k += 5) add(p_[k].y[0] - was[k].y[0], 0.03);
    add((p_[0].y[0] - was[0].y[0]) / (was[0].y[0] + 0.03), 0.05);
    return c;
  }
  // Points where the star changes fast and none to spare where it does not. A new point stands midway in mass.
  void remesh() {
    double most = 1e-30;
    for (const auto& p : p_) most = std::max(most, std::fabs(p.L));
    const double f = 1 / o_.fineness;
    const auto apart = [&](const Point& a, const Point& b, double dm, bool deep) {
      double c = std::max({std::fabs(std::log(a.P / b.P)) / 0.12, std::fabs(a.lnT - b.lnT) / 0.05, std::fabs(a.L - b.L) / (0.04 * most), dm / (0.02 * M_), std::fabs(a.y[0] - b.y[0]) / 0.02, std::fabs(a.y[2] - b.y[2]) / 2e-4});
      if (!deep) c = std::max(c, (b.lnr - a.lnr) / 0.12);
      return c * f;
    };
    std::vector<Point> q{p_[0]};
    std::vector<double> dm;
    for (std::size_t k = 0; k + 1 < p_.size(); k++) {
      const double c = apart(p_[k], p_[k + 1], dm_[k], k < 12);
      if (c > 1.25) {
        Point mid = p_[k];
        const auto &a = p_[k], &b = p_[k + 1];
        mid.lnr = std::log(0.5 * (std::exp(3 * a.lnr) + std::exp(3 * b.lnr))) / 3;
        mid.lnrho = 0.5 * (a.lnrho + b.lnrho); mid.lnT = 0.5 * (a.lnT + b.lnT); mid.L = 0.5 * (a.L + b.L);
        for (std::size_t i = 0; i < mid.y.size(); i++) mid.y[i] = 0.5 * (a.y[i] + b.y[i]);
        mid.boiling = a.boiling && b.boiling;
        q.push_back(mid); q.push_back(b);
        dm.push_back(0.5 * dm_[k]); dm.push_back(0.5 * dm_[k]);
      } else if (k + 2 < p_.size() && k > 0 && p_[k].boiling == p_[k + 1].boiling && p_[k + 1].boiling == p_[k + 2].boiling && apart(p_[k], p_[k + 2], dm_[k] + dm_[k + 1], k < 12) < 0.55) {
        q.push_back(p_[k + 2]); dm.push_back(dm_[k] + dm_[k + 1]);
        k++;
      } else { q.push_back(p_[k + 1]); dm.push_back(dm_[k]); }
    }
    if (dm == dm_) return;  // a split and a merge may leave the same number of points
    p_ = std::move(q); dm_ = std::move(dm);
    derive();
  }

  // A star that boils throughout, all on one adiabat from its centre to its skin, of the centre's temperature asked for.
  void begin() {
    const auto m = blend(birth_);
    struct Shell { double lnr, lnrho, lnT, m; };
    const auto build = [&](double lnrho, std::vector<Shell>* keep) {
      double lnT = std::log(o_.start), lr = lnrho;
      auto q = physis::thermodynamics::stellar_matter(m, std::exp(lr), std::exp(lnT));
      const double Pc = q.pressure, rc = std::exp(lnrho), r0 = std::sqrt(0.004 * Pc * 3 / (2 * std::numbers::pi * G_ * rc * rc));
      double r = r0, M = 4 * std::numbers::pi / 3 * rc * r0 * r0 * r0;
      const auto along = [&](double h, double at_lr, double at_lnT, double& to_lr, double& to_lnT) {  // the adiabat, by its midpoint
        const auto a = physis::thermodynamics::stellar_matter(m, std::exp(at_lr), std::exp(at_lnT));
        const auto b = physis::thermodynamics::stellar_matter(m, std::exp(at_lr + 0.5 * h / a.gamma1), std::exp(at_lnT + 0.5 * h * a.adiabatic_gradient));
        to_lr = at_lr + h / b.gamma1; to_lnT = at_lnT + h * b.adiabatic_gradient;
        return b;
      };
      for (int i = 0; i < 4000; i++) {
        if (keep) keep->push_back({std::log(r), lr, lnT, M});
        const double P = q.pressure, rho = std::exp(lr), T = std::exp(lnT);
        if (P < 2.0 / 3 * G_ * M / (r * r * (*opacity_)(m, birth_[0] * net_.species(0).A, rho, T)) || T < 2500) return std::pair{M, T};
        const double h = -0.08;
        double nr, nT;
        const auto mid = along(h, lr, lnT, nr, nT);
        // in r² and M^{2/3}, which begin at the centre evenly
        const auto pace = [&](double r2, double m23, double P0, double rho0) { const double R = std::sqrt(r2), m1 = std::pow(m23, 1.5); return std::pair{-2 * P0 * R * r2 / (G_ * m1 * rho0), -8 * std::numbers::pi / 3 * r2 * r2 * P0 / (G_ * m1 * std::sqrt(m23))}; };
        const double s = r * r, w = std::pow(M, 2.0 / 3);
        const auto one = pace(s, w, P, rho);
        const auto two = pace(s + 0.5 * h * one.first, w + 0.5 * h * one.second, mid.pressure, std::exp(lr + 0.5 * (nr - lr)));
        r = std::sqrt(s + h * two.first); M = std::pow(w + h * two.second, 1.5);
        lr = nr; lnT = nT;
        q = physis::thermodynamics::stellar_matter(m, std::exp(lr), std::exp(lnT));
      }
      throw std::runtime_error("Star: the first star has no skin");
    };
    // at one central temperature, a denser star is a lighter one: M ∝ T^{3/2}ρ^{−1/2}
    const double guess = std::log(8400 * std::pow(o_.start / 7.4e6, 3) / (o_.mass * o_.mass));
    const double lnrho = calx::solvers::brent([&](double x) { return std::log(build(x, nullptr).first / M_); }, guess - 2, guess + 2, 1e-8).x;
    std::vector<Shell> s;
    build(lnrho, &s);
    p_.clear(); dm_.clear();
    m0_ = s[0].m;
    for (const auto& x : s) { Point p; p.lnr = x.lnr; p.lnrho = x.lnrho; p.lnT = x.lnT; p.y = birth_; p.boiling = true; p_.push_back(p); }
    for (std::size_t k = 0; k + 1 < s.size(); k++) dm_.push_back(s[k + 1].m - s[k].m);
    const double part = M_ / s.back().m;  // what the root left
    m0_ *= part;
    for (double& d : dm_) d *= part;
    masses();
    const double L = 4 * std::numbers::pi * physis::radiation::stefan_boltzmann * std::exp(2 * p_.back().lnr + 4 * p_.back().lnT) / solar_luminosity;
    double heat = 0;
    for (std::size_t k = 0; k < p_.size(); k++) heat += weight(k) * std::exp(p_[k].lnT);
    double within = 0;
    for (std::size_t k = 0; k < p_.size(); k++) { within += (k ? 0.5 * dm_[k - 1] * std::exp(p_[k - 1].lnT) + 0.5 * dm_[k - 1] * std::exp(p_[k].lnT) : m0_ * std::exp(p_[0].lnT)); p_[k].L = L * within / heat; }
    // The adiabatic seed can be far from the transport solution in the outer layers.
    // Continue the temperature gradient from the adiabat to the physical one at
    // fixed mass and heating. Only the final solution is used for time evolution.
    const double source = L * solar_luminosity / heat;
    if (!relax(0, source, 0)) throw std::runtime_error("Star: adiabatic seed did not settle");
    double step = 0.25;
    for (double fraction = 0; fraction < 1;) {
      const auto saved = p_;
      const double next = std::min(1.0, fraction + step);
      if (relax(0, source, next)) {
        fraction = next;
        step = std::min(0.25, step * 2);
      } else {
        p_ = saved;
        step *= 0.5;
        if (step < 1.0 / 256) throw std::runtime_error("Star: initial transport solution did not settle");
      }
    }
    remesh();
    // 0.3% of the Kelvin–Helmholtz time
    next_ = 0.003 * G_ * M_ * M_ / (std::exp(p_.back().lnr) * p_.back().L * solar_luminosity);
  }

  StarOptions o_;
  std::shared_ptr<const Opacity> opacity_;
  calx::scheduler::ThreadPool* pool_;
  nuclear::Network net_;
  std::vector<std::size_t> quick_;
  std::vector<double> birth_;
  double inert_ = 0, M_ = 0, m0_ = 0, age_ = 0, dt_ = 0, next_ = 0;
  std::vector<Point> p_;
  std::vector<double> dm_;
  int rounds_ = 0;

 public:
  std::function<void(int, double, double, double)> trace_;  // for a look at the iteration: round, the greatest residual, the greatest correction, the part taken
};

}  // namespace astronomy::stars
