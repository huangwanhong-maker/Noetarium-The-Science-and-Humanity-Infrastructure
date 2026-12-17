// Matter's spectrum beyond linear theory, by two models fitted to simulations. What one says against the other is how
// well the clumping of matter is known.
//
// 1. Halofit (Smith et al. 2003, MNRAS 341, 1311) with the constants of Takahashi et al. (2012, ApJ 761, 152, appendix):
//    a quasi-linear part that dies beyond the wavenumber k_σ where the Gaussian-smoothed contrast is one, and a part of
//    the haloes, their constants functions of the spectrum's slope and curvature there. Fitted within 5% to k = 1 and
//    10% to k = 10 h/Mpc.
//
// 2. The halo model made accurate (HMcode), as of 2016 (Mead et al. 2015, MNRAS 454, 1958, with the constants of 2016,
//    MNRAS 459, 1468, Table 1), which Planck's last analysis used, and as of 2020 (Mead et al. 2021, MNRAS 502, 1401). All
//    matter is in haloes of Navarro, Frenk and White's form, as many as Sheth and Tormen count, their inside rescaled:
//
//      Δ² = [(Δ²_2H)^α + (Δ²_1H)^α]^{1/α},   Δ²_1H = D₁(k) 4π (k/2π)³ ρ̄⁻¹ ∫ M(ν) W²(ν^η k, M) f(ν) dν,   ν = δ_c/σ(M),   (1)
//
//    haloes as concentrated as c = B (1 + z_f)/(1 + z), z_f when a hundredth of them had gathered (Bullock et al. 2001).
//    2016: Δ²_2H = [1 − f tanh²(kσ_d/√f)] Δ²_lin with σ_d² = ⅓∫ d ln k Δ²_lin/k² the displacement, D₁ = 1 − e^{−(k/k_*)²}.
//    2020: the linear spectrum's sound waves blurred, P − (1 − e^{−k²σ_d²}) P_wave, times 1 − f x/(1 + x), x = (k/k_d)^{n_d};
//    D₁ = y/(1 + y), y = (k/k_*)⁴; δ_c and Δ_v by fits to spherical collapse (Mead 2017). The constants are in the code,
//    beside their names. Massive neutrinos, a share f_ν of matter, do not gather in haloes: σ(M) is the cold matter's and
//    the baryons'. The authors give 5% to k = 10 h/Mpc for z ≤ 1 (2016), and 2.5% rms, 16% at worst, for z ≤ 2 (2020).
//
// None of them knows what exploding stars and black holes do to the gas, some tens of per cent at k ≈ 10 h/Mpc.
//
// Checks: tests/check_structure.cpp.

#pragma once

#include <optional>

#include <astronomy/cosmology/structure.hpp>
#include <calx/special_functions/exponential_integrals.hpp>

namespace astronomy::cosmology {

enum class Clumping { none, halofit, haloes_2016, haloes };  // the last as of 2020

// Halofit at one redshift: what turns the linear spectrum there into the clumped one.
class Halofit {
 public:
  // matter's share of the critical density then, and dark energy's with its w
  Halofit(const MatterPower& linear, double matter_share, double dark_share = 0, double w = -1) {
    // Gaussian windows: σ²(R) = ∫ d ln k Δ² e^{−k²R²}
    const auto moments = [&](double R, double& s, double& n, double& c) {
      double m0 = 0, m1 = 0, m2 = 0;
      const auto part = [&](double a, double b, double panel) {
        m0 += linear.integrate([&](double k) { return std::exp(-k * k * R * R); }, a, b, panel);
        m1 += linear.integrate([&](double k) { const double y = k * R; return 2 * y * y * std::exp(-y * y); }, a, b, panel);
        m2 += linear.integrate([&](double k) { const double y = k * R; return (4 * y * y - 4 * y * y * y * y) * std::exp(-y * y); }, a, b, panel);
      };
      part(1e-6, 7 / R, 0.2);
      s = std::sqrt(m0);
      n = -3 + m1 / m0;                        // n = −3 − d ln σ²/d ln R
      c = (m1 / m0) * (m1 / m0) + m2 / m0;     // C = −d² ln σ²/d (ln R)²
    };
    double s, n, c;
    moments(1e-4, s, n, c);
    if (!(s > 1)) { linear_ = true; return; }  // nothing has collapsed
    const double R = std::exp(calx::solvers::brent([&](double l) { moments(std::exp(l), s, n, c); return std::log(s); }, std::log(1e-4), std::log(100.0), 1e-10).x);
    moments(R, s, n, c);
    k_ = 1 / R;
    const double n2 = n * n, n3 = n2 * n, n4 = n2 * n2, dark = dark_share * (1 + w);
    a_ = std::pow(10, 1.5222 + 2.8553 * n + 2.3706 * n2 + 0.9903 * n3 + 0.2250 * n4 - 0.6038 * c + 0.1749 * dark);
    b_ = std::pow(10, -0.5642 + 0.5864 * n + 0.5716 * n2 - 1.5474 * c + 0.2279 * dark);
    c_ = std::pow(10, 0.3698 + 2.0404 * n + 0.8161 * n2 + 0.5869 * c);
    gamma_ = 0.1971 - 0.0843 * n + 0.8460 * c;
    alpha_ = std::fabs(6.0835 + 1.3373 * n - 0.1959 * n2 - 5.5274 * c);
    beta_ = 2.0379 - 0.7354 * n + 0.3157 * n2 + 1.2490 * n3 + 0.3980 * n4 - 0.1682 * c;
    nu_ = std::pow(10, 5.2105 + 3.6902 * n);
    f1_ = std::pow(matter_share, -0.0307);
    f2_ = std::pow(matter_share, -0.0585);
    f3_ = std::pow(matter_share, 0.0743);
  }
  double nonlinear_wavenumber() const { return k_; }  // where σ = 1, 1/Mpc; 0 where nothing is
  // Δ² from the linear Δ² at k
  double operator()(double k, double linear) const {
    if (linear_) return linear;
    const double y = k / k_;
    const double quasi = linear * std::pow(1 + linear, beta_) / (1 + alpha_ * linear) * std::exp(-y / 4 - y * y / 8);
    const double halo = a_ * std::pow(y, 3 * f1_) / (1 + b_ * std::pow(y, f2_) + std::pow(c_ * f3_ * y, 3 - gamma_)) / (1 + nu_ / (y * y));
    return quasi + halo;
  }

 private:
  bool linear_ = false;
  double k_ = 0, a_ = 0, b_ = 0, c_ = 0, gamma_ = 0, alpha_ = 0, beta_ = 0, nu_ = 0, f1_ = 1, f2_ = 1, f3_ = 1;
};

// W(k, M) of a halo of Navarro, Frenk and White's form cut at c scale radii, x = k r_s; one at long waves.
inline double halo_window(double x, double c) {
  const double mass = std::log1p(c) - c / (1 + c);
  if (x * (1 + c) < 1e-4) return 1;
  const auto far = calx::special_functions::sine_cosine_integrals((1 + c) * x), near = calx::special_functions::sine_cosine_integrals(x);
  return ((far.cosine - near.cosine) * std::cos(x) + (far.sine - near.sine) * std::sin(x) - std::sin(c * x) / ((1 + c) * x)) / mass;
}

// The halo model of (1) for one universe: what its haloes need of it, kept for every redshift.
class HaloModel;

// The model at one redshift.
class HaloPower {
 public:
  // Δ² from the linear Δ² at k
  double operator()(double k, double linear) const {
    if (linear_) return linear;
    return std::pow(std::pow(two_haloes(k, linear), alpha_) + std::pow(one_halo(k), alpha_), 1 / alpha_);
  }
  double two_haloes(double k, double linear) const {
    if (first_version_) {
      const double t = std::tanh(k * displacement_ / std::sqrt(damping_));
      return linear * (1 - damping_ * t * t);
    }
    const double x = std::pow(k / damped_at_, damped_power_), s = k * displacement_;
    return (linear + std::expm1(-s * s) * wave(k, linear)) * (1 - damping_ * x / (1 + x));
  }
  double one_halo(double k) const {
    double sum = 0;
    for (const Halo& g : haloes_) { const double w = halo_window(k * g.scale, g.concentration); sum += g.weight * w * w; }
    const double y = k / first_, rise = first_version_ ? -std::expm1(-y * y) : y * y * y * y / (1 + y * y * y * y);
    return rise * 4 * std::numbers::pi * std::pow(k / (2 * std::numbers::pi), 3) / density_ * sum;
  }

 private:
  friend class HaloModel;
  struct Halo { double weight, scale, concentration; };
  bool linear_ = false, first_version_ = false;
  double displacement_ = 0, damping_ = 0, damped_at_ = 1, damped_power_ = 1, first_ = 0, density_ = 0, alpha_ = 1;
  calx::approximation::Spline smooth_;  // what the sound waves ride on, over the fit without them, against ln k
  std::shared_ptr<const EisensteinHu> fit_;
  double tilt_ = 1;
  std::vector<Halo> haloes_;
  double bare(double k) const { const double T = fit_->smooth(k); return std::pow(k, 3 + tilt_) * T * T; }
  double wave(double k, double linear) const {
    const double l = std::log(k);
    return l <= smooth_.front() || l >= smooth_.back() ? 0 : linear - smooth_(l) * bare(k);
  }
};

class HaloModel {
 public:
  explicit HaloModel(const Contents& c, Clumping version = Clumping::haloes) : HaloModel(c.h, matter_density_parameter(c), c.baryons, c.tilt, 1 - (c.baryons + c.cold_matter) / matter_density_parameter(c), c.curvature, c.w0, c.wa, c.temperature, version) {}
  // by ω_m with the neutrinos' share of it, ω_b, the tilt, Ω_k and dark energy's w₀ and w_a
  HaloModel(double h, double matter, double baryons, double tilt, double neutrinos = 0, double curvature = 0, double w0 = -1, double wa = 0, double temperature = 2.7255, Clumping version = Clumping::haloes)
      : h_(h), matter_(matter / (h * h)), neutrinos_(neutrinos), tilt_(tilt), first_version_(version == Clumping::haloes_2016),
        universe_(without_light(h, matter_, 1 - matter_ - curvature, w0, wa)), growth_(universe_, matter_), fit_(std::make_shared<EisensteinHu>(matter, baryons, temperature)) {
    if (version != Clumping::haloes && version != Clumping::haloes_2016) throw std::invalid_argument("cosmology::HaloModel: one of the two versions");
    density_ = matter * critical_density_per_h2() * std::pow(megaparsec, 3) / solar_mass;
    // growth gathered, ∫ D d ln a
    std::vector<double> l, d;
    for (int i = 0; i <= 700; i++) { l.push_back(-7 + 0.01 * i); d.push_back(growth_.raw(std::exp(l.back()))); }
    gathered_ = calx::approximation::Spline(l, d);
    before_ = d.front();
    if (w0 != -1 || wa != 0 || curvature != 0) {  // dark energy's haloes form at other times (Dolag et al. 2004)
      const physis::gravitation::Growth plain(without_light(h, matter_, 1 - matter_, -1, 0), matter_);
      const auto ratio = [&](double a) { return growth_.raw(a) / plain.raw(a); };
      std::vector<double> r;
      for (const double x : l) r.push_back(ratio(std::exp(x)));
      plain_ = calx::approximation::Spline(l, r);
      other_ = true;
    }
  }

  // from the linear spectrum at z, and the same of what gathers (cold matter and baryons) where neutrinos are heavy
  HaloPower at(double z, const MatterPower& linear, const MatterPower* gathering = nullptr) const {
    const MatterPower& cold = gathering ? *gathering : linear;
    const double a = 1 / (1 + z), share = universe_.share(0, a);
    HaloPower p;
    p.first_version_ = first_version_;
    p.density_ = density_;
    p.fit_ = fit_;
    p.tilt_ = tilt_;
    const double s8 = sphere_variance(first_version_ ? linear : cold, 8 / h_).sigma;
    p.displacement_ = std::sqrt(linear.integrate([](double k) { return 1 / (k * k); }) / 3);
    double threshold, dense, bloating, least, collapse;
    if (first_version_) {
      threshold = (1.59 + 0.0314 * std::log(s8)) * (1 + 0.0123 * std::log10(share)) * (1 + 0.262 * neutrinos_);  // δ_c
      dense = 418 * std::pow(share, -0.352) * (1 + 0.916 * neutrinos_);                                          // Δ_v
      const double moved = std::sqrt(linear.integrate([&](double k) { const double w = sphere_window(k * 100 / h_); return w * w / (k * k); }) / 3);
      p.damping_ = 0.0095 * std::pow(moved * h_, 1.37);  // f, from the displacement of spheres of 100 h⁻¹ Mpc
      p.first_ = 0.584 / p.displacement_;                // k_*
      bloating = 0.603 - 0.3 * s8;                       // η
      least = 3.13;                                      // B
      collapse = 1;
    } else {
      const double g = growth_.raw(a) / a, G = (before_ + gathered_.integral(-7, std::log(a))) / a, m = std::log10(share);
      const auto f = [&](double p0, double p1, double p2, double p3) { return p0 + p1 * (1 - g) + p2 * (1 - g) * (1 - g) + p3 * (1 - G); };
      threshold = 1.686 * (1 - 0.041 * neutrinos_) * (1 + f(-0.0069, -0.0208, 0.0312, 0.0021) * m + f(0.0001, -0.0647, -0.0417, 0.0646));
      dense = 177.7 * (1 + 0.763 * neutrinos_) * (1 + f(-0.79, -10.17, 2.51, 6.51) * m + f(-1.89, 0.38, 18.8, -15.87) * m * m);
      p.damped_at_ = 0.05699 * std::pow(s8, -1.089) * h_;  // k_d
      p.damped_power_ = 2.853;                             // n_d
      p.damping_ = 0.2696 * std::pow(s8, 0.9403);          // f
      p.first_ = 0.05618 * std::pow(s8, -1.013) * h_;      // k_*
      bloating = 0.1281 * std::pow(s8, -0.3644);           // η
      least = 5.196;                                       // B
      collapse = threshold;
      p.smooth_ = smoothed(linear);
    }
    if (other_) least *= std::pow(plain_(std::log(1.0 / 11)) / plain_(std::log(a)), first_version_ ? 1.5 : 1.0);
    // σ against the radius of the sphere each halo came from, over every mass that counts
    std::vector<double> lr, ls, slope;
    for (double l = std::log(3e-4); l < std::log(60.0); l += step) {
      const Variance v = sphere_variance(cold, std::exp(l));
      lr.push_back(l);
      ls.push_back(std::log(v.sigma));
      slope.push_back(v.slope);
    }
    const calx::approximation::Spline sigma(lr, ls);
    if (ls.front() < std::log(collapse)) { p.linear_ = true; return p; }  // nothing has collapsed
    const double unit = calx::solvers::brent([&](double l) { return sigma(l) - std::log(collapse); }, lr.front(), lr.back(), 1e-12).x;
    const double index = -3 - 2 * sigma.derivative(unit);
    p.alpha_ = first_version_ ? 3.24 * std::pow(1.85, index) : 1.875 * std::pow(1.603, index);
    const double now = growth_.raw(a), count = 1 / (std::sqrt(std::numbers::pi / (2 * 0.707)) * (1 + std::pow(2, -0.3) * std::tgamma(0.2) / std::sqrt(std::numbers::pi)));
    for (std::size_t i = 0; i < lr.size(); i++) {
      const double nu = threshold / std::exp(ls[i]);
      if (nu > 8) break;
      const double radius = std::exp(lr[i]), mass = 4 * std::numbers::pi / 3 * density_ * radius * radius * radius;
      // when a hundredth of the mass had gathered: D(z_f)/D(z) σ(M/100) = δ_c
      const double small = lr[i] + std::log(0.01) / 3;
      const double needed = threshold / std::exp(small < lr.front() ? ls.front() + slope.front() * (small - lr.front()) : sigma(small)) * now;
      double formed = a;
      if (needed < now) formed = std::exp(calx::solvers::brent([&](double l) { return std::log(growth_.raw(std::exp(l)) / needed); }, std::log(1e-4), std::log(a), 1e-8).x);
      const double c = least * a / formed, virial = radius / std::cbrt(dense);  // comoving
      // M f(ν) dν, dν = ν |d ln σ/d ln R| d ln R
      const double f = count * (1 + std::pow(0.707 * nu * nu, -0.3)) * std::exp(-0.707 * nu * nu / 2);
      p.haloes_.push_back({mass * f * nu * std::fabs(slope[i]) * step * (1 - neutrinos_) * (1 - neutrinos_), virial / c * std::pow(nu, bloating), c});
    }
    return p;
  }

 private:
  static constexpr double step = 0.15;
  double h_, matter_, neutrinos_, tilt_;
  bool first_version_, other_ = false;
  physis::gravitation::Universe universe_;
  physis::gravitation::Growth growth_;
  std::shared_ptr<const EisensteinHu> fit_;
  double density_ = 0, before_ = 0;
  calx::approximation::Spline gathered_, plain_;

  static physis::gravitation::Universe without_light(double h, double matter, double dark, double w0, double wa) {
    return physis::gravitation::Universe(physis::gravitation::hubble_rate(100 * h), {physis::gravitation::matter(matter), {.omega = dark, .w0 = w0, .wa = wa}});
  }
  // Δ² over the fit without sound waves, smoothed in ln k by a normal law of width 0.25
  calx::approximation::Spline smoothed(const MatterPower& p) const {
    constexpr double from = -7.5, to = 2.5, h = 0.025, width = 0.25;
    constexpr int reach = 40, n = static_cast<int>((to - from) / h + 0.5);
    std::vector<double> r, w, x, y;
    for (int i = -reach; i <= n + reach; i++) { const double k = std::exp(from + h * i), T = fit_->smooth(k); r.push_back(p.variance_per_log(k) / (std::pow(k, 3 + tilt_) * T * T)); }
    double total = 0;
    for (int j = -reach; j <= reach; j++) { w.push_back(std::exp(-0.5 * (h * j / width) * (h * j / width))); total += w.back(); }
    for (int i = 0; i <= n; i++) {
      double s = 0;
      for (int j = 0; j <= 2 * reach; j++) s += w[static_cast<std::size_t>(j)] * r[static_cast<std::size_t>(i + j)];
      x.push_back(from + h * i);
      y.push_back(s / total);
    }
    return {std::move(x), std::move(y)};
  }
};

// Halofit for a universe at a redshift.
inline Halofit halofit(const MatterPower& linear, const Contents& c, double z) {
  const auto u = universe(c);
  const double a = 1 / (1 + z), matter = (u.share(0, a) + u.share(1, a) + u.share(4, a));
  return Halofit(linear, matter, u.share(5, a), u.fluids()[5].w(a));
}

// The potential raised as matter's spectrum is at the same wave and time, its source.
inline void clump(LinearFields& f, const Medium& m, Clumping how, calx::scheduler::ThreadPool& pool) {
  if (how == Clumping::none) return;
  const Contents& c = m.recombination().contents();
  std::optional<HaloModel> haloes;
  if (how != Clumping::halofit) haloes.emplace(c, how);
  calx::scheduler::parallel_for(pool, f.eta.size(), 1, [&](std::size_t lo, std::size_t hi, std::size_t) {
    for (std::size_t t = lo; t < hi; t++) {
      const MatterPower linear = spectrum(f, c, t);
      const double z = std::max(0.0, 1 / std::exp(m.log_scale(f.eta[t])) - 1);
      const auto raise = [&](const auto& model) {
        for (std::size_t i = 0; i < f.k.size(); i++) { const double d = linear.variance_per_log(f.k[i]); f.weyl[i][t] *= std::sqrt(model(f.k[i], d) / d); }
      };
      if (how == Clumping::halofit) raise(halofit(linear, c, z));
      else { const MatterPower gathering = spectrum(f, c, t, true); raise(haloes->at(z, linear, &gathering)); }
    }
  });
}

}  // namespace astronomy::cosmology
