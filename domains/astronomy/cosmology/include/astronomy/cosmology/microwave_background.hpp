// The spectra of the microwave background: its temperature (TT), its polarisation (EE) and what the two share (TE),
// and the potential by which matter on the way bends its light (φφ), from the waves of perturbations.hpp by
// integrating along the line of sight (Seljak and Zaldarriaga 1996, ApJ 469, 437), and the same spectra as the
// bending leaves them (Challinor and Lewis 2005, PRD 71, 103010).
//
// Primary spectra. The sources of eqs. (1) and (2) of perturbations.hpp are found for some 300 wavenumbers, spaced
// by a third of a radian of the sound waves' phase, and read between them by splines; the integrals over time and
// over k are trapezium sums in smooth maps of equal spacing, which for integrands limited in frequency converge
// faster than any power once no oscillation is missed. With P(k) = A_s (k/k₀)^{n_s − 1},
//
//   C_ℓ^{XY} = 4π ∫ (dk/k) P(k) X_ℓ(k) Y_ℓ(k).                                                        (1)
//
// Spherical Bessel functions are tabulated with their derivatives every quarter and read by Hermite's cubic; j″
// comes from Bessel's equation. Spectra are found at some 140 multipoles and splined between them.
//
// The lensing potential, φ_ℓ = −∫dη (φ + ψ) (χ_* − χ)/(χ χ_*) j_ℓ(kχ), χ = η₀ − η, is integrated as it stands to ℓ = 45;
// beyond, by Limber's approximation, C_ℓ^{φφ} = 8π²/(ℓ + ½)³ ∫ χ dχ [(χ_* − χ)/(χ_* χ)]² P_W(k = (ℓ + ½)/χ, χ) with W =
// (φ + ψ)/2 (Lewis and Challinor 2006, Phys. Rep. 429, 1, §3), which lets the waves be short (to 10/Mpc). W² is raised
// as a model of clumping raises matter's spectrum at the same k and time (clumping.hpp), unless asked not to: it adds a
// seventh to C^{φφ} at ℓ = 1000, and half a per cent to the lensed TT at 2500.
//
// Lensed spectra. Bending moves light by 2.7 minutes of arc, coherently over degrees. The correlation functions of
// the lensed sky are sums over the unlensed spectra with the bending's own correlations C_gl(β), C_gl,2(β) to second
// order in C_gl,2 (Challinor and Lewis 2005, eqs. 37, 46–48), in Wigner's functions d^ℓ_mn, and are turned back into
// spectra by Gauss–Legendre quadrature. Only the difference from the unlensed is turned back.
//
// Accuracy, against the spectra that Planck publishes for its best fit, made by CAMB (tests/check_microwave_background):
// TT, TE and EE within 5 × 10⁻⁴ rms for ℓ = 30 to 2000; TT 0.2 to 0.3% lower below ℓ = 10, where ours agree with the
// multipoles of the whole hierarchy to 3 × 10⁻⁵, and where six parameters of ours fitted to the spectra published for ACT's
// sixth release meet them within 10⁻³. C^{φφ} is as well known as the clumping: the models of clumping.hpp differ by 3% at
// ℓ = 1000 and by 10% at 2500. Left out: what perturbations.hpp leaves out, and the light added on the way (the
// Sunyaev–Zel'dovich effects, galaxies).
//
// Units: C_ℓ as (ΔT/T)²; `microkelvin` gives D_ℓ = ℓ(ℓ + 1)C_ℓ/2π in μK².
//
// Checks: tests/check_microwave_background.cpp.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <numbers>
#include <span>
#include <stdexcept>
#include <thread>
#include <vector>

#include <astronomy/cosmology/clumping.hpp>
#include <calx/approximation/spline.hpp>
#include <calx/quadrature/gauss.hpp>
#include <calx/scheduler/parallel_for.hpp>
#include <calx/special_functions/bessel.hpp>

namespace astronomy::cosmology {

struct Spectra {  // by multipole, from ℓ = 0 (with ℓ < 2 empty); dimensionless
  std::vector<double> tt, te, ee, bb, pp;
  std::size_t last() const { return tt.size() - 1; }
};

// ℓ(ℓ + 1)C/2π in μK², for a temperature in K.
inline double microkelvin(const std::vector<double>& c, std::size_t l, double temperature = 2.7255) {
  const double t = temperature * 1e6, w = static_cast<double>(l) * (static_cast<double>(l) + 1);
  return c.at(l) * w / (2 * std::numbers::pi) * t * t;
}
// [ℓ(ℓ + 1)]² C^{φφ}/2π, as it is drawn.
inline double lensing_power(const std::vector<double>& c, std::size_t l) {
  const double w = static_cast<double>(l) * (static_cast<double>(l) + 1);
  return c.at(l) * w * w / (2 * std::numbers::pi);
}

struct SpectraOptions {
  std::size_t last = 2500;       // the greatest multipole
  double reach = 2.4;            // k_max η₀ / ℓ_max, and no less than 3600 of k_max η₀, where damping has ended the sound
  double detail = 1;             // finer grids above one
  bool potential = true;         // the lensing potential too
  Clumping clumping = Clumping::haloes;  // of matter, in Limber's part of the potential
  std::size_t threads = 0;       // 0: every one the machine has
};

namespace detail {

// A grid t_i, the image of equal spacing by a map whose local step is `step(t)`, with the trapezium's weights.
struct MappedGrid {
  std::vector<double> x, w;
};
template <class Step>
inline MappedGrid mapped_grid(double a, double b, Step&& step) {
  // dt/du = step(t) by Runge–Kutta of order 4, in four parts for each unit of u
  const auto on = [&](double t, double du) {
    for (int j = 0; j < 4; j++) {
      const double h = du / 4, k1 = step(t), k2 = step(t + h / 2 * k1), k3 = step(t + h / 2 * k2), k4 = step(t + h * k3);
      t += h / 6 * (k1 + 2 * k2 + 2 * k3 + k4);
    }
    return t;
  };
  // how long [a, b] is in u: whole units, and what remains by Simpson's rule
  double total = 0, t = a;
  for (double next = on(t, 1); next < b; next = on(t, 1)) { t = next; total += 1; }
  for (int i = 0; i < 8; i++) { const double h = (b - t) / 8, x = t + i * h; total += h / 6 * (1 / step(x) + 4 / step(x + h / 2) + 1 / step(x + h)); }
  MappedGrid g;
  const int m = std::max(2, static_cast<int>(std::ceil(total)));
  const double du = total / m;
  g.x.push_back(a);
  for (int i = 1; i < m; i++) g.x.push_back(on(g.x.back(), du));
  g.x.push_back(b);
  if (!(g.x[g.x.size() - 2] < b)) throw std::logic_error("cosmology::mapped_grid: a step too uneven for its map");
  g.w.resize(g.x.size());
  for (std::size_t i = 0; i < g.x.size(); i++) g.w[i] = du * step(g.x[i]) * (i == 0 || i + 1 == g.x.size() ? 0.5 : 1);
  return g;
}

// Natural cubic splines through many functions known at the same nodes: values[node][function].
class ManySplines {
 public:
  ManySplines(std::vector<double> x, std::vector<std::vector<double>> y) : x_(std::move(x)), y_(std::move(y)) {
    const std::size_t n = x_.size(), m = y_.front().size();
    s_.assign(n, std::vector<double>(m, 0));
    std::vector<double> c(n, 0), b(n, 1);
    for (std::size_t i = 1; i + 1 < n; i++) {
      const double h0 = x_[i] - x_[i - 1], h1 = x_[i + 1] - x_[i], p = 2 * (h0 + h1) - h0 * c[i - 1];
      c[i] = h1 / p;
      b[i] = p;
      for (std::size_t j = 0; j < m; j++) s_[i][j] = (6 * ((y_[i + 1][j] - y_[i][j]) / h1 - (y_[i][j] - y_[i - 1][j]) / h0) - h0 * s_[i - 1][j]) / p;
    }
    for (std::size_t i = n - 1; i-- > 1;)
      for (std::size_t j = 0; j < m; j++) s_[i][j] -= c[i] * s_[i + 1][j];
  }
  void at(double x, std::vector<double>& out) const {
    const std::size_t i = std::min<std::size_t>(std::max<std::ptrdiff_t>(std::upper_bound(x_.begin(), x_.end(), x) - x_.begin() - 1, 0), x_.size() - 2);
    const double h = x_[i + 1] - x_[i], b = (x - x_[i]) / h, a = 1 - b, p = (a * a * a - a) * h * h / 6, q = (b * b * b - b) * h * h / 6;
    const auto &y0 = y_[i], &y1 = y_[i + 1], &s0 = s_[i], &s1 = s_[i + 1];
    out.resize(y0.size());
    for (std::size_t j = 0; j < out.size(); j++) out[j] = a * y0[j] + b * y1[j] + p * s0[j] + q * s1[j];
  }

 private:
  std::vector<double> x_;
  std::vector<std::vector<double>> y_, s_;
};

// j_ℓ and j_ℓ′ for chosen ℓ on x = 0, h, 2h, …
class BesselTable {
 public:
  static constexpr double h = 0.25;
  BesselTable(const std::vector<int>& ells, double x_max, calx::scheduler::ThreadPool& pool) : ells_(ells), n_(static_cast<std::size_t>(std::ceil(x_max / h)) + 2) {
    j_.assign(ells.size(), {});
    for (auto& v : j_) v.resize(2 * n_);
    calx::scheduler::parallel_for(pool, n_, 64, [&](std::size_t lo, std::size_t hi, std::size_t) {
      std::vector<double> all(static_cast<std::size_t>(ells_.back()) + 2);
      for (std::size_t i = lo; i < hi; i++) {
        const double x = h * static_cast<double>(i);
        calx::special_functions::spherical_bessel(all.size() - 1, x, all.data());
        for (std::size_t e = 0; e < ells_.size(); e++) {
          const auto l = static_cast<std::size_t>(ells_[e]);
          j_[e][2 * i] = static_cast<float>(all[l]);
          j_[e][2 * i + 1] = static_cast<float>(x == 0 ? 0 : static_cast<double>(l) / x * all[l] - all[l + 1]);
        }
      }
    });
  }
  // where j_ℓ is first worth reading: below it |j_ℓ| < 10⁻⁸ or so
  double first(std::size_t e) const { const double l = ells_[e] + 0.5; return std::max(0.0, l - 7 * std::cbrt(l)); }
  // j and j′ at x > 0
  void at(std::size_t e, double x, double& j, double& d) const {
    const double u = x / h;
    const auto i = static_cast<std::size_t>(u);
    if (i + 1 >= n_) throw std::out_of_range("cosmology::BesselTable: an argument beyond the table");
    const double t = u - static_cast<double>(i), L = static_cast<double>(ells_[e]) * (ells_[e] + 1);
    const float* p = j_[e].data() + 2 * i;
    const double x0 = h * static_cast<double>(i), x1 = x0 + h;
    const double j0 = p[0], d0 = p[1], j1 = p[2], d1 = p[3];
    const double s0 = i == 0 ? 0 : -2 * d0 / x0 - (1 - L / (x0 * x0)) * j0, s1 = -2 * d1 / x1 - (1 - L / (x1 * x1)) * j1;
    const double t2 = t * t, t3 = t2 * t, a = 2 * t3 - 3 * t2 + 1, b = (t3 - 2 * t2 + t) * h, c = -2 * t3 + 3 * t2, g = (t3 - t2) * h;
    j = a * j0 + b * d0 + c * j1 + g * d1;
    d = a * d0 + b * s0 + c * d1 + g * s1;
  }

 private:
  std::vector<int> ells_;
  std::size_t n_;
  std::vector<std::vector<float>> j_;
};

inline std::vector<int> chosen_multipoles(std::size_t last) {
  std::vector<int> l;
  const int end = static_cast<int>(last);
  for (int i = 2; i <= end;) {
    l.push_back(i);
    i += i < 12 ? 1 : i < 30 ? 3 : i < 60 ? 5 : i < 150 ? 10 : i < 300 ? 18 : 25;
  }
  while (l.back() != end) l.push_back(end);
  return l;
}

}  // namespace detail

// C_ℓ^{φφ} at chosen multipoles from the potential's history, for light from χ_* (Mpc) seen at η₀.
inline std::vector<double> lensing_potential(const LinearFields& f, const Contents& c, const std::vector<int>& ells, double eta0, double chi_star, calx::scheduler::ThreadPool& pool) {
  using std::numbers::pi;
  constexpr int whole = 45;  // Limber's approximation is within 2 × 10⁻⁴ beyond
  std::vector<double> lk, out(ells.size(), 0);
  for (const double k : f.k) lk.push_back(std::log(k));
  const double last = f.k.back();
  const detail::ManySplines weyl(lk, f.weyl);
  const auto few = static_cast<std::size_t>(std::upper_bound(ells.begin(), ells.end(), whole) - ells.begin());
  if (few > 0) {
    // waves with fewer than 1500 radians on the way: the integral over χ as it stands; the rest: f(χ) = 2W(1/χ − 1/χ_*)
    // where j_ℓ first rises, with the factor that makes it exact for f = 1/χ
    std::vector<double> ks;
    const double middle = 1500 / chi_star;
    for (double k = 0.1 / chi_star; k < middle; k += std::min(0.02 * k, 0.4 / chi_star)) ks.push_back(k);
    const std::size_t direct = ks.size();
    for (double k = middle; k < last; k *= 1.01) ks.push_back(k);
    std::vector<std::vector<double>> part(ks.size(), std::vector<double>(few, 0));
    calx::scheduler::parallel_for(pool, ks.size(), 8, [&](std::size_t lo, std::size_t hi, std::size_t) {
      std::vector<double> row, j(static_cast<std::size_t>(ells[few - 1]) + 1);
      for (std::size_t i = lo; i < hi; i++) {
        const double k = ks[i], power = 4 * pi * primordial(c, k);
        weyl.at(std::log(k), row);
        const calx::approximation::Spline along(f.eta, row);
        if (i < direct) {
          const int n = 2 * std::max(100, static_cast<int>(std::ceil(2 * k * chi_star)));
          const double h = chi_star / n;
          std::vector<double>& P = part[i];
          for (int q = 1; q < n; q++) {
            const double chi = q * h, w = (q % 2 ? 4 : 2) * 2 * along(eta0 - chi) * (chi_star - chi) / (chi_star * chi);
            calx::special_functions::spherical_bessel(j.size() - 1, k * chi, j.data());
            for (std::size_t e = 0; e < few; e++) P[e] += w * j[static_cast<std::size_t>(ells[e])];
          }
          for (double& p : P) p = power * p * p * h * h / 9;
        } else {
          for (std::size_t e = 0; e < few; e++) {
            const double l = ells[e], chi = (l + 0.5) / k;
            const double at_rise = 0.5 * std::sqrt(pi) * 0.5 * std::exp(std::lgamma(0.5 * l) - std::lgamma(0.5 * l + 1.5));  // ∫ j_ℓ(x)/x dx
            const double p = at_rise * 2 * along(eta0 - chi) * (chi_star - chi) / chi_star;
            part[i][e] = power * p * p;
          }
        }
      }
    });
    for (std::size_t i = 0; i + 1 < ks.size(); i++)
      for (std::size_t e = 0; e < few; e++) out[e] += 0.5 * (part[i][e] + part[i + 1][e]) * std::log(ks[i + 1] / ks[i]);
  }
  const auto rule = calx::quadrature::gauss_legendre(100);
  std::vector<double> row;
  for (std::size_t e = few; e < ells.size(); e++) {
    const double nu = ells[e] + 0.5, near = std::log(std::max(nu / last, 1e-3 * chi_star)), width = 0.5 * (std::log(chi_star) - near);
    double sum = 0;
    for (std::size_t g = 0; g < rule.x.size(); g++) {
      const double chi = std::exp(near + width * (1 + rule.x[g])), k = nu / chi;
      weyl.at(std::log(k), row);
      const double W = calx::approximation::Spline(f.eta, row)(eta0 - chi), geometry = (chi_star - chi) / chi_star;
      sum += width * rule.w[g] * geometry * geometry * primordial(c, k) * W * W;
    }
    out[e] = 8 * pi * pi / (nu * nu * nu) * sum;
  }
  return out;
}

// The spectra as they leave the last scattering, unlensed; pp the lensing potential's.
inline Spectra primary_spectra(const Waves& waves, const SpectraOptions& o = {}) {
  if (o.last < 10) throw std::invalid_argument("cosmology::primary_spectra: ten multipoles or more");
  const Medium& m = waves.medium();
  const Contents& c = m.recombination().contents();
  const double eta0 = m.today(), reach = std::max(o.reach * static_cast<double>(o.last), 3600.0) / eta0, f = 1 / o.detail;
  calx::scheduler::ThreadPool pool(o.threads ? o.threads : std::max(1u, std::thread::hardware_concurrency()));
  // times: from z = 2100, where nothing is seen, close through recombination and wider after
  const double begin = m.at(std::log(1 / 2101.0)).eta;
  const auto eta_step = [&](double e) { return f * (1.4 + (std::min(8.0, 2.2 / reach) - 1.4) * 0.5 * (1 + std::tanh((e - 750) / 160))); };
  const auto time = detail::mapped_grid(begin, eta0 * (1 - 1e-9), eta_step);
  const std::size_t nt = time.x.size();
  // wavenumbers of the sources: a tenth of k at first; then close enough for the quadrupole that the reionised gas
  // saw, j₂(k(η_re − η_*)), which turns every 0.0013/Mpc; from 0.02/Mpc 0.0022 (a third of a radian of the sound's phase)
  const double least = 0.04 / eta0;
  const auto widest = [](double k) { const double u = std::pow(k / 0.011, 3); return (1.6e-4 + 0.0022 * u) / (1 + u); };
  const auto coarse = detail::mapped_grid(least, reach, [&](double k) { return f * 0.13 * k / (1 + 0.13 * k / widest(k)); });
  const std::size_t nk = coarse.x.size();
  std::vector<std::vector<double>> sources(nk, std::vector<double>(4 * nt));
  // the potential's and matter's history for lensing, on a coarser web of the same times
  std::vector<std::size_t> when;
  const double star = m.at(std::log(1 / (1 + m.recombination().last_scattering()))).eta, chi_star = eta0 - star;
  if (o.potential)
    for (int i = 0; i <= 60; i++) {
      const double want = star + (time.x.back() - star) * (1 - std::pow(1 - i / 60.0, 1.5));
      auto t = static_cast<std::size_t>(std::lower_bound(time.x.begin(), time.x.end(), want) - time.x.begin());
      t = std::min(t, nt - 1);
      if (when.empty() || t > when.back()) when.push_back(t);
    }
  LinearFields field;
  for (const std::size_t t : when) field.eta.push_back(time.x[t]);
  for (const double k : coarse.x) field.add(k, when.size());
  calx::scheduler::parallel_for(pool, nk, 1, [&](std::size_t lo, std::size_t hi, std::size_t) {
    for (std::size_t q = lo; q < hi; q++) {
      const std::size_t i = nk - 1 - q;
      const auto w = waves.follow(coarse.x[i], time.x);
      for (std::size_t t = 0; t < nt; t++) {
        double* s = sources[i].data() + 4 * t;
        s[0] = w[t].monopole; s[1] = w[t].doppler; s[2] = w[t].quadrupole; s[3] = w[t].polarisation;
      }
      for (std::size_t t = 0; t < when.size(); t++) field.set(i, t, w[when[t]]);
    }
  });
  const detail::ManySplines table(coarse.x, std::move(sources));
  // the fine wavenumbers: the spectra's integrands repeat within π/η₀ = 2.2 × 10⁻⁴/Mpc
  const double dk = f * 0.55 * std::numbers::pi / eta0;
  const auto fine = detail::mapped_grid(least, reach, [&](double k) { return dk * k / (k + 12 / eta0); });
  const auto ells = detail::chosen_multipoles(o.last);
  const detail::BesselTable bessel(ells, reach * (eta0 - begin) + 1, pool);
  const std::size_t ne = ells.size();
  struct Part { std::vector<double> tt, te, ee; };
  // each wavenumber's part in its own slot, so that the sum does not depend on the threads
  std::vector<Part> parts(fine.x.size());
  calx::scheduler::parallel_for(pool, fine.x.size(), 8, [&](std::size_t lo, std::size_t hi, std::size_t) {
    std::vector<double> s;
    for (std::size_t i = lo; i < hi; i++) {
      const double k = fine.x[i], power = 4 * std::numbers::pi * fine.w[i] / k * primordial(c, k);
      table.at(k, s);
      Part& p = parts[i];
      p.tt.assign(ne, 0); p.te.assign(ne, 0); p.ee.assign(ne, 0);
      for (std::size_t e = 0; e < ne; e++) {
        const double l = ells[e], L = l * (l + 1), x0 = bessel.first(e);
        double T = 0, E = 0;
        for (std::size_t t = 0; t < nt; t++) {
          const double chi = eta0 - time.x[t], x = k * chi;
          if (x < x0 || x <= 0) break;  // later is nearer, and smaller still
          double j, d;
          bessel.at(e, x, j, d);
          const double* q = s.data() + 4 * t;
          const double second = -2 * d / x - (1 - L / (x * x)) * j;
          T += time.w[t] * (q[0] * j + q[1] * d + q[2] * (3 * second + j));
          E += time.w[t] * q[3] * j / (x * x);
        }
        E *= std::sqrt((l + 2) * (l + 1) * l * (l - 1));
        p.tt[e] = power * T * T; p.te[e] = power * T * E; p.ee[e] = power * E * E;
      }
    }
  });
  std::vector<double> x(ne), tt(ne), te(ne), ee(ne), pp(ne);
  for (std::size_t e = 0; e < ne; e++) x[e] = ells[e];
  for (const Part& p : parts)
    for (std::size_t e = 0; e < ne; e++) { tt[e] += p.tt[e]; te[e] += p.te[e]; ee[e] += p.ee[e]; }
  if (o.potential) {
    // the potential needs shorter waves than light's own spectra, and matter clumped
    const double k1 = std::max(10.0, 1.2 * reach);
    auto more = matter_wavenumbers(reach, k1);
    more.erase(more.begin());
    const auto beyond = linear_fields(waves, more, field.eta, pool);
    for (std::size_t i = 0; i < beyond.k.size(); i++) { field.k.push_back(beyond.k[i]); field.weyl.push_back(beyond.weyl[i]); field.matter.push_back(beyond.matter[i]); field.gathering.push_back(beyond.gathering[i]); }
    clump(field, m, o.clumping, pool);
    pp = lensing_potential(field, c, ells, eta0, chi_star, pool);
  }
  // between the multipoles, splines of what varies slowly
  Spectra out;
  const std::size_t n = o.last + 1;
  const auto fill = [&](const std::vector<double>& v, std::vector<double>& to, double power) {
    std::vector<double> y(ne);
    for (std::size_t e = 0; e < ne; e++) y[e] = v[e] * std::pow(x[e] * (x[e] + 1), power);
    const calx::approximation::Spline s(x, y);
    to.assign(n, 0);
    for (std::size_t l = 2; l < n; l++) { const double d = static_cast<double>(l); to[l] = s(d) / std::pow(d * (d + 1), power); }
  };
  fill(tt, out.tt, 1); fill(te, out.te, 1); fill(ee, out.ee, 1);
  out.bb.assign(n, 0);
  if (o.potential) fill(pp, out.pp, 2); else out.pp.assign(n, 0);
  return out;
}

// The spectra as bent light shows them. The unlensed must reach some hundreds of multipoles beyond those wanted:
// what is returned to `last` draws on the rest.
inline Spectra lensed_spectra(const Spectra& s, std::size_t last, std::size_t threads = 0) {
  const std::size_t L = s.last();
  if (last > L) throw std::invalid_argument("cosmology::lensed_spectra: no further than the unlensed spectra");
  const std::size_t n = L + 600;
  const auto rule = calx::quadrature::gauss_legendre(n);
  calx::scheduler::ThreadPool pool(threads ? threads : std::max(1u, std::thread::hardware_concurrency()));
  using std::numbers::pi;
  // the bending's variance, C_gl(0)
  double zero = 0;
  for (std::size_t l = 2; l <= L; l++) { const double d = static_cast<double>(l); zero += (2 * d + 1) / (4 * pi) * d * (d + 1) * s.pp[l]; }
  // Wigner's d^ℓ_mn, m ≥ |n|, for every ℓ at once by the recurrence in ℓ; positive at small angles
  const auto wigner = [&](int mm, int nn, double cb, std::vector<double>& d) {
    d.assign(L + 2, 0);
    const double ch = std::sqrt(0.5 * (1 + cb)), sh = std::sqrt(std::max(0.0, 0.5 * (1 - cb)));
    const double start = std::exp(0.5 * (std::lgamma(2 * mm + 1) - std::lgamma(mm + nn + 1) - std::lgamma(mm - nn + 1)));
    const auto l0 = static_cast<std::size_t>(mm);
    d[l0] = start * std::pow(ch, mm + nn) * std::pow(sh, mm - nn);
    for (std::size_t l = std::max<std::size_t>(l0, 1); l <= L; l++) {
      const double e = static_cast<double>(l), f = e + 1;
      if (l0 == 0 && l == 1) d[1] = cb;
      const double up = e * std::sqrt((f * f - mm * mm) * (f * f - nn * nn)), down = f * std::sqrt((e * e - mm * mm) * (e * e - nn * nn));
      d[l + 1] = ((2 * e + 1) * (e * f * cb - mm * nn) * d[l] - (l > l0 ? down * d[l - 1] : 0)) / up;
    }
  };
  struct Part { std::vector<double> tt, te, plus, minus; };
  std::vector<Part> parts(pool.size());
  for (auto& p : parts) { p.tt.assign(last + 1, 0); p.te = p.plus = p.minus = p.tt; }
  // whole rows of quadrature nodes to threads, in fixed shares, so that the sums are the same each time
  pool.run([&](std::size_t thread) {
    Part& p = parts[thread];
    std::vector<double> d00, d11, d1m1, d20, d22, d2m2, d31, d3m1, d3m3, d40, d4m2, d4m4;
    for (std::size_t g = thread; g < n; g += pool.size()) {
      const double cb = rule.x[g];
      wigner(0, 0, cb, d00); wigner(1, 1, cb, d11); wigner(1, -1, cb, d1m1); wigner(2, 0, cb, d20); wigner(2, 2, cb, d22); wigner(2, -2, cb, d2m2);
      wigner(3, 1, cb, d31); wigner(3, -1, cb, d3m1); wigner(3, -3, cb, d3m3); wigner(4, 0, cb, d40); wigner(4, -2, cb, d4m2); wigner(4, -4, cb, d4m4);
      double gl = 0, gl2 = 0;
      for (std::size_t l = 2; l <= L; l++) { const double e = static_cast<double>(l), w = (2 * e + 1) / (4 * pi) * e * (e + 1) * s.pp[l]; gl += w * d11[l]; gl2 += w * d1m1[l]; }
      const double sigma2 = zero - gl;
      double xt = 0, xx = 0, xp = 0, xm = 0;
      for (std::size_t l = 2; l <= L; l++) {
        const double e = static_cast<double>(l), q = e * (e + 1), w = (2 * e + 1) / (4 * pi);
        const double damp = std::exp(-q * sigma2 / 4);
        const double X000 = damp, X000p = -q / 4 * damp, X220 = 0.25 * std::sqrt((e + 2) * (e + 1) * e * (e - 1)) * damp;
        const double X022 = std::exp(-(q - 4) * sigma2 / 4), X022p = -(q - 4) / 4 * X022;
        const double X121 = -0.5 * std::sqrt((e + 2) * (e - 1)) * damp, X132 = -0.5 * std::sqrt(std::max(0.0, (e + 3) * (e - 2))) * damp, X242 = 0.25 * std::sqrt(std::max(0.0, (e + 4) * (e + 3) * (e - 2) * (e - 3))) * damp;
        xt += w * s.tt[l] * ((X000 * X000 - 1) * d00[l] + 8 / q * gl2 * X000p * X000p * d1m1[l] + gl2 * gl2 * (X000p * X000p * d00[l] + X220 * X220 * d2m2[l]));
        const double sum = s.ee[l] + s.bb[l], difference = s.ee[l] - s.bb[l];
        xp += w * sum * ((X022 * X022 - 1) * d22[l] + 2 * gl2 * X132 * X121 * d31[l] + gl2 * gl2 * (X022p * X022p * d22[l] + X242 * X220 * d40[l]));
        xm += w * difference * ((X022 * X022 - 1) * d2m2[l] + gl2 * (X121 * X121 * d1m1[l] + X132 * X132 * d3m3[l]) + 0.5 * gl2 * gl2 * (2 * X022p * X022p * d2m2[l] + X220 * X220 * d00[l] + X242 * X242 * d4m4[l]));
        xx += w * s.te[l] * ((X022 * X000 - 1) * d20[l] + gl2 * 2 * X000p / std::sqrt(q) * (X121 * d11[l] + X132 * d3m1[l]) + 0.5 * gl2 * gl2 * ((2 * X022p * X000p + X220 * X220) * d20[l] + X220 * X242 * d4m2[l]));
      }
      const double w = 2 * pi * rule.w[g];
      for (std::size_t l = 2; l <= last; l++) { p.tt[l] += w * xt * d00[l]; p.te[l] += w * xx * d20[l]; p.plus[l] += w * xp * d22[l]; p.minus[l] += w * xm * d2m2[l]; }
    }
  });
  Spectra out;
  out.tt.assign(last + 1, 0);
  out.te = out.ee = out.bb = out.tt;
  out.pp.assign(s.pp.begin(), s.pp.begin() + static_cast<std::ptrdiff_t>(last) + 1);
  for (std::size_t l = 2; l <= last; l++) {
    double a = 0, b = 0, c = 0, d = 0;
    for (const Part& p : parts) { a += p.tt[l]; b += p.te[l]; c += p.plus[l]; d += p.minus[l]; }
    out.tt[l] = s.tt[l] + a;
    out.te[l] = s.te[l] + b;
    out.ee[l] = s.ee[l] + 0.5 * (c + d);
    out.bb[l] = s.bb[l] + 0.5 * (c - d);
  }
  return out;
}

// Both steps from the contents alone: what is seen, to ℓ = last.
inline Spectra observed_spectra(const Contents& c, SpectraOptions o = {}) {
  const std::size_t last = o.last;
  o.last = last + (last > 1000 ? 700 : 300);
  o.potential = true;
  const Waves w(std::make_shared<Medium>(std::make_shared<Recombination>(c)));
  return lensed_spectra(primary_spectra(w, o), last, o.threads);
}

}  // namespace astronomy::cosmology
