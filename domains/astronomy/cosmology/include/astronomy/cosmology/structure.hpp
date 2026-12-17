// Matter gathered: its linear spectrum from the waves of perturbations.hpp or from published fits, how strongly it
// varies, its correlations with the mark the sound left on them, and the haloes it collapsed into (Peebles 1980; Mo, van
// den Bosch and White 2010, Galaxy Formation and Evolution, ch. 6–7). Its clumping beyond linear theory is clumping.hpp's.
//
// With the primordial spectrum P(k) of the curvature and δ_m(k, z) the contrast its unit makes,
//
//   P_m(k, z) = 2π²/k³ P(k) δ_m²,   Δ² = k³P_m/2π²,   σ²(R) = ∫ d ln k Δ² W²(kR),                        (1)
//
// W(x) = 3(sin x − x cos x)/x³ for a sphere; σ₈ is σ at 8 h⁻¹ Mpc.
//
// Fits of the transfer function: Bardeen, Bond, Kaiser and Szalay (1986), and Eisenstein and Hu (1998, ApJ 496, 605)
// with the baryons' sound waves (their §2–3) and without (§4.2).
//
// Haloes. The comoving number density of haloes of mass M (which held a sphere of radius R of the mean density) is
//
//   dn/d ln M = (ρ_m/M) f(σ) |d ln σ/d ln M|                                                             (2)
//
// with f from Press and Schechter (1974), Sheth and Tormen (1999) or Tinker et al. (2008, ApJ 688, 709, for haloes
// of Δ times the mean density). Their bias against the matter is Sheth and Tormen's (1999). A halo's inside follows
// Navarro, Frenk and White (1997), ρ ∝ 1/[x(1 + x)²], x = r/r_s.
//
// The correlation function is ξ(r) = ∫ d ln k Δ² sin(kr)/(kr) e^{−k²s²}, its shortest waves damped for the sum.
//
// Units: k in 1/Mpc, P in Mpc³, masses in M_☉, lengths comoving Mpc, not divided by h unless said.
//
// Checks: tests/check_structure.cpp.

#pragma once

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <numbers>
#include <stdexcept>
#include <thread>
#include <vector>

#include <astronomy/cosmology/perturbations.hpp>
#include <calx/approximation/spline.hpp>
#include <calx/quadrature/gauss.hpp>
#include <calx/scheduler/parallel_for.hpp>
#include <calx/solvers/roots.hpp>
#include <physis/gravitation/growth.hpp>

namespace astronomy::cosmology {

inline constexpr double solar_mass = 1.988409870698051e30;  // kg: the nominal GM_☉ over CODATA 2018's G

// A spectrum of matter at one redshift, given between two wavenumbers and continued beyond them as powers.
class MatterPower {
 public:
  MatterPower(std::vector<double> k, std::vector<double> p) {
    for (double& v : k) v = std::log(v);
    for (double& v : p) v = std::log(v);
    const std::size_t n = k.size();
    low_ = (p[1] - p[0]) / (k[1] - k[0]);
    high_ = (p[n - 1] - p[n - 2]) / (k[n - 1] - k[n - 2]);
    s_ = calx::approximation::Spline(std::move(k), std::move(p));
  }
  double operator()(double k) const {  // Mpc³
    const double l = std::log(k), a = s_.front(), b = s_.back();
    if (l < a) return std::exp(s_(a) + low_ * (l - a));
    if (l > b) return std::exp(s_(b) + high_ * (l - b));
    return std::exp(s_(l));
  }
  double variance_per_log(double k) const { return (*this)(k) * k * k * k / (2 * std::numbers::pi * std::numbers::pi); }  // Δ²
  double first() const { return std::exp(s_.front()); }
  double last() const { return std::exp(s_.back()); }

  // ∫ d ln k Δ²(k) w(k) over every wave that counts.
  template <class W>
  double integrate(W&& w, double from = 1e-6, double to = 1e4, double panel = 0.25) const {
    static const auto rule = calx::quadrature::gauss_legendre(12);
    const double a = std::log(from), b = std::log(to);
    const int n = std::max(1, static_cast<int>(std::ceil((b - a) / panel)));
    double sum = 0;
    for (int i = 0; i < n; i++)
      sum += rule.on(a + (b - a) * i / n, a + (b - a) * (i + 1) / n, [&](double l) { const double k = std::exp(l); return variance_per_log(k) * w(k); });
    return sum;
  }

 private:
  calx::approximation::Spline s_;
  double low_ = 0, high_ = 0;
};

// W of a sphere, and its slope d W/d x · x.
inline double sphere_window(double x) { return x < 0.02 ? 1 - x * x / 10 + x * x * x * x / 280 : 3 * (std::sin(x) - x * std::cos(x)) / (x * x * x); }
inline double sphere_window_slope(double x) { return x < 0.02 ? -x * x / 5 + x * x * x * x / 70 : 3 * std::sin(x) / x - 3 * sphere_window(x); }

// σ(R), R in Mpc; and d ln σ/d ln R.
struct Variance {
  double sigma = 0, slope = 0;
};
inline Variance sphere_variance(const MatterPower& p, double R) {
  // the window falls as x⁻², so Δ²W² is summed to x = 60, in panels short beside its turns
  double s = 0, d = 0;
  const auto part = [&](double from, double to, double panel) {
    s += p.integrate([&](double k) { const double w = sphere_window(k * R); return w * w; }, from, to, panel);
    d += p.integrate([&](double k) { return 2 * sphere_window(k * R) * sphere_window_slope(k * R); }, from, to, panel);
  };
  part(1e-6, 1 / R, 0.25);
  part(1 / R, 100 / R, 0.04);
  return {std::sqrt(s), d / (2 * s)};
}
inline double sigma_8(const MatterPower& p, double h) { return sphere_variance(p, 8 / h).sigma; }

// Wavenumbers between two, both among them: close where the sound waves mark matter's spectrum, wide elsewhere.
inline std::vector<double> matter_wavenumbers(double from, double to) {
  std::vector<double> k;
  for (double x = from; x < to / 1.001;) { k.push_back(x); x += x < 0.5 ? 0.12 * x / (1 + 0.12 * x / 0.006) : 0.12 * x; }
  k.push_back(to);
  return k;
}

// Linear matter and the potential at chosen times and wavenumbers: what weak lensing and the clustering of matter
// are made of. Rows by k (1/Mpc), columns by conformal time.
struct LinearFields {
  std::vector<double> k, eta;
  std::vector<std::vector<double>> weyl;    // (φ + ψ)/2
  std::vector<std::vector<double>> matter;  // the contrast, comoving
  std::vector<std::vector<double>> gathering;  // the same without the massive neutrinos, which haloes do not hold
  void set(std::size_t i, std::size_t t, const Wave& v) { weyl[i][t] = 0.5 * (v.phi + v.psi); matter[i][t] = v.matter; gathering[i][t] = v.gathering; }
  void add(double wave, std::size_t times) { k.push_back(wave); for (auto* f : {&weyl, &matter, &gathering}) f->emplace_back(times); }
};
inline LinearFields linear_fields(const Waves& w, const std::vector<double>& wavenumbers, const std::vector<double>& times, calx::scheduler::ThreadPool& pool) {
  LinearFields f;
  f.eta = times;
  const std::size_t n = wavenumbers.size();
  for (const double k : wavenumbers) f.add(k, times.size());
  calx::scheduler::parallel_for(pool, n, 1, [&](std::size_t lo, std::size_t hi, std::size_t) {
    for (std::size_t j = lo; j < hi; j++) {
      const std::size_t i = n - 1 - j;  // the dear ones first
      const auto waves = w.follow(f.k[i], times);
      for (std::size_t t = 0; t < times.size(); t++) f.set(i, t, waves[t]);
    }
  });
  return f;
}

// The spectrum of matter at one of the times, or of what gathers alone.
inline MatterPower spectrum(const LinearFields& f, const Contents& c, std::size_t time, bool gathering = false) {
  std::vector<double> p(f.k.size());
  for (std::size_t i = 0; i < p.size(); i++) {
    const double k = f.k[i], d = (gathering ? f.gathering : f.matter)[i][time];
    p[i] = 2 * std::numbers::pi * std::numbers::pi / (k * k * k) * primordial(c, k) * d * d;
  }
  return MatterPower(f.k, std::move(p));
}

// The spectra of linear matter at redshifts, in the order given, from the waves themselves, to k = last (1/Mpc).
struct MatterPowers {
  std::vector<MatterPower> matter, gathering;
};
inline MatterPowers linear_power(const Waves& w, const std::vector<double>& redshifts, double last = 15, std::size_t threads = 0) {
  const Medium& m = w.medium();
  std::vector<std::pair<double, std::size_t>> order;
  for (std::size_t i = 0; i < redshifts.size(); i++) order.push_back({m.at(std::min(0.0, -std::log1p(redshifts[i]))).eta * (1 - 1e-12), i});
  std::sort(order.begin(), order.end());
  std::vector<double> times;
  std::vector<std::size_t> column(redshifts.size());
  for (std::size_t t = 0; t < order.size(); t++) { times.push_back(order[t].first); column[order[t].second] = t; }
  calx::scheduler::ThreadPool pool(threads ? threads : std::max(1u, std::thread::hardware_concurrency()));
  const LinearFields f = linear_fields(w, matter_wavenumbers(1e-5, last), times, pool);
  MatterPowers out;
  for (const std::size_t t : column) { out.matter.push_back(spectrum(f, m.recombination().contents(), t)); out.gathering.push_back(spectrum(f, m.recombination().contents(), t, true)); }
  return out;
}

// Transfer functions of matter by published fits; k in 1/Mpc. All tend to one at long waves.
inline double transfer_bbks(double k, double gamma_h) {  // Γh = Ω_m h² for cold matter alone
  const double q = k / gamma_h;
  return q < 1e-9 ? 1 : std::log1p(2.34 * q) / (2.34 * q) * std::pow(1 + 3.89 * q + std::pow(16.1 * q, 2) + std::pow(5.46 * q, 3) + std::pow(6.71 * q, 4), -0.25);
}

class EisensteinHu {
 public:
  // ω_m with the baryons, ω_b, T in K
  EisensteinHu(double matter, double baryons, double temperature = 2.7255) : om_(matter), fb_(baryons / matter) {
    const double t = temperature / 2.7, t2 = t * t, t4 = t2 * t2;
    z_eq_ = 2.50e4 * matter / t4;
    k_eq_ = 7.46e-2 * matter / t2;
    const double b1 = 0.313 * std::pow(matter, -0.419) * (1 + 0.607 * std::pow(matter, 0.674)), b2 = 0.238 * std::pow(matter, 0.223);
    z_d_ = 1291 * std::pow(matter, 0.251) / (1 + 0.659 * std::pow(matter, 0.828)) * (1 + b1 * std::pow(baryons, b2));
    const auto R = [&](double z) { return 31.5 * baryons / t4 * (1000 / z); };
    const double Rd = R(z_d_), Req = R(z_eq_);
    s_ = 2 / (3 * k_eq_) * std::sqrt(6 / Req) * std::log((std::sqrt(1 + Rd) + std::sqrt(Rd + Req)) / (1 + std::sqrt(Req)));
    silk_ = 1.6 * std::pow(baryons, 0.52) * std::pow(matter, 0.73) * (1 + std::pow(10.4 * matter, -0.95));
    const double a1 = std::pow(46.9 * matter, 0.670) * (1 + std::pow(32.1 * matter, -0.532)), a2 = std::pow(12.0 * matter, 0.424) * (1 + std::pow(45.0 * matter, -0.582));
    alpha_c_ = std::pow(a1, -fb_) * std::pow(a2, -fb_ * fb_ * fb_);
    const double c1 = 0.944 / (1 + std::pow(458 * matter, -0.708)), c2 = std::pow(0.395 * matter, -0.0266);
    beta_c_ = 1 / (1 + c1 * (std::pow(1 - fb_, c2) - 1));
    const double y = (1 + z_eq_) / (1 + z_d_), G = y * (-6 * std::sqrt(1 + y) + (2 + 3 * y) * std::log((std::sqrt(1 + y) + 1) / (std::sqrt(1 + y) - 1)));
    alpha_b_ = 2.07 * k_eq_ * s_ * std::pow(1 + Rd, -0.75) * G;
    beta_b_ = 0.5 + fb_ + (3 - 2 * fb_) * std::sqrt(std::pow(17.2 * matter, 2) + 1);
    beta_node_ = 8.41 * std::pow(matter, 0.435);
    smooth_s_ = 44.5 * std::log(9.83 / matter) / std::sqrt(1 + 10 * std::pow(baryons, 0.75));
    smooth_alpha_ = 1 - 0.328 * std::log(431 * matter) * fb_ + 0.38 * std::log(22.3 * matter) * fb_ * fb_;
    theta2_ = t2;
  }
  double sound_horizon() const { return s_; }  // Mpc
  double drag_epoch() const { return z_d_; }
  double operator()(double k) const {
    const double q = k / (13.41 * k_eq_), ks = k * s_;
    const double f = 1 / (1 + std::pow(ks / 5.4, 4));
    const double Tc = f * shape(q, 1, beta_c_) + (1 - f) * shape(q, alpha_c_, beta_c_);
    const double node = s_ / std::cbrt(1 + std::pow(beta_node_ / ks, 3)), x = k * node;
    const double Tb = (shape(q, 1, 1) / (1 + std::pow(ks / 5.2, 2)) + alpha_b_ / (1 + std::pow(beta_b_ / ks, 3)) * std::exp(-std::pow(k / silk_, 1.4))) * (x < 1e-4 ? 1 : std::sin(x) / x);
    return fb_ * Tb + (1 - fb_) * Tc;
  }
  // without the sound waves (their eqs. 26, 28–31)
  double smooth(double k) const {
    const double g = om_ * (smooth_alpha_ + (1 - smooth_alpha_) / (1 + std::pow(0.43 * k * smooth_s_, 4))), q = k * theta2_ / g;
    const double L = std::log(2 * std::numbers::e + 1.8 * q), C = 14.2 + 731 / (1 + 62.5 * q);
    return L / (L + C * q * q);
  }

 private:
  double om_, fb_, z_eq_, k_eq_, z_d_, s_, silk_, alpha_c_, beta_c_, alpha_b_, beta_b_, beta_node_, smooth_s_, smooth_alpha_, theta2_;
  static double shape(double q, double alpha, double beta) {
    const double L = std::log(std::numbers::e + 1.8 * beta * q), C = 14.2 / alpha + 386 / (1 + 69.9 * std::pow(q, 1.08));
    return L / (L + C * q * q);
  }
};

// ξ(r), r in Mpc.
inline double correlation(const MatterPower& p, double r, double soften = 0.3) {
  // panels no wider than half a turn of the sine
  double sum = p.integrate([&](double k) { return std::sin(k * r) / (k * r) * std::exp(-k * k * soften * soften); }, 1e-6, 0.5 / r, 0.25);
  static const auto rule = calx::quadrature::gauss_legendre(12);
  const double last = 6 / soften;
  for (double k = 0.5 / r; k < last;) {
    const double next = std::min({k + 2.5 / r, k * 1.3, last});
    sum += rule.on(k, next, [&](double q) { return p.variance_per_log(q) / q * std::sin(q * r) / (q * r) * std::exp(-q * q * soften * soften); });
    k = next;
  }
  return sum;
}

enum class HaloCount { press_schechter, sheth_tormen, tinker };

// f(σ) of (2), for a threshold δ_c; Tinker's for haloes of `overdensity` times the mean at redshift z.
inline double halo_multiplicity(HaloCount kind, double sigma, double threshold = 1.686, double z = 0, double overdensity = 200) {
  const double nu = threshold / sigma;
  if (kind == HaloCount::press_schechter) return std::sqrt(2 / std::numbers::pi) * nu * std::exp(-nu * nu / 2);
  if (kind == HaloCount::sheth_tormen) {
    const double a = 0.707, p = 0.3, A = 0.3222, n2 = a * nu * nu;
    return A * std::sqrt(2 * a / std::numbers::pi) * (1 + std::pow(n2, -p)) * nu * std::exp(-n2 / 2);
  }
  if (!(overdensity >= 200 && overdensity <= 3200)) throw std::domain_error("halo_multiplicity: Tinker's fits run from 200 to 3200 times the mean");
  static const calx::approximation::Spline
      A0({std::log10(200.0), std::log10(300.0), std::log10(400.0), std::log10(600.0), std::log10(800.0), std::log10(1200.0), std::log10(1600.0), std::log10(2400.0), std::log10(3200.0)}, {0.186, 0.200, 0.212, 0.218, 0.248, 0.255, 0.260, 0.260, 0.260}, calx::approximation::Ends::natural),
      a0(A0.nodes(), {1.47, 1.52, 1.56, 1.61, 1.87, 2.13, 2.30, 2.53, 2.66}, calx::approximation::Ends::natural),
      b0(A0.nodes(), {2.57, 2.25, 2.05, 1.87, 1.59, 1.51, 1.46, 1.44, 1.41}, calx::approximation::Ends::natural),
      c0(A0.nodes(), {1.19, 1.27, 1.34, 1.45, 1.58, 1.80, 1.97, 2.24, 2.44}, calx::approximation::Ends::natural);
  const double l = std::log10(overdensity);
  const double A = A0(l) * std::pow(1 + z, -0.14), a = a0(l) * std::pow(1 + z, -0.06), alpha = std::pow(10, -std::pow(0.75 / std::log10(overdensity / 75), 1.2)), b = b0(l) * std::pow(1 + z, -alpha);
  return A * (std::pow(sigma / b, -a) + 1) * std::exp(-c0(l) / (sigma * sigma));
}

// dn/d ln M, per comoving Mpc³, for M in M_☉; `matter` is ω_m.
inline double halo_density(const MatterPower& p, double matter, double mass, HaloCount kind = HaloCount::tinker, double z = 0, double overdensity = 200) {
  const double rho = matter * critical_density_per_h2() * std::pow(megaparsec, 3) / solar_mass;  // M_☉/Mpc³
  const double R = std::cbrt(3 * mass / (4 * std::numbers::pi * rho));
  const Variance v = sphere_variance(p, R);
  return rho / mass * halo_multiplicity(kind, v.sigma, 1.686, z, overdensity) * std::fabs(v.slope) / 3;
}

// The clustering of haloes over that of matter (Sheth and Tormen 1999, eq. 12).
inline double halo_bias(double sigma, double threshold = 1.686) {
  const double a = 0.707, p = 0.3, n2 = a * threshold * threshold / (sigma * sigma);
  return 1 + (n2 - 1) / threshold + 2 * p / (threshold * (1 + std::pow(n2, p)));
}

}  // namespace astronomy::cosmology
