// What the records of the sky say of the universe's contents: supernovae as candles, the acoustic oscillations as a ruler, and the
// microwave background's angle; and the universes they leave.
//
// Candles. A type Ia supernova standardised to the magnitude m obeys m = M + 5 log₁₀[(1 + z_hel) D_M(z)/10 pc], M one unknown
// number that hides H₀. With C the covariance of the errors, r = m − 5 log₁₀(…) and 1 a column of ones, M under no prior leaves
//
//   χ² = rᵀC⁻¹r − (1ᵀC⁻¹r)²/(1ᵀC⁻¹1)                                                                     (1)
//
// (Conley et al. 2011, ApJS 192, 1, App. C). Nearer than z = 0.01 the galaxies' own motions rule (Brout et al. 2022).
//
// Ruler. Galaxies keep the sound horizon at the drag epoch, r_d: D_M/r_d across the sky, D_H/r_d = c/(H r_d) along it, and D_V = (z D_M² D_H)^{1/3}
// where only their mean is seen.
//
// The microwave background for the expansion alone: its acoustic angle θ* = r*/D_M(z*), ω_b and ω_b + ω_c, Gaussian, as DESI's second
// release compresses them (arXiv:2503.14738, App. A, eqs. A1, A2), free of what happened late.
//
// `Ruler` gives z*, r*, z_d and r_d for any ω_b and ω_c near Planck's from our own recombination, laid out once as a quadratic in their
// logarithms (within 10⁻⁵): a chain asks for it tens of thousands of times.
//
// Data: the registry's pantheon-plus, desi-dr2-bao and planck-2018-spectra, read by the caller's paths. Units: Mpc, magnitudes.
//
// Checks: tests/check_inference.cpp.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <astronomy/cosmology/contents.hpp>
#include <astronomy/cosmology/recombination.hpp>
#include <calx/approximation/spline.hpp>
#include <calx/linalg/dense.hpp>
#include <calx/quadrature/gauss.hpp>

namespace astronomy::cosmology {

// A Gaussian law of several numbers at once, kept as the factor of its covariance: χ² by one substitution.
class CorrelatedErrors {
 public:
  CorrelatedErrors() = default;
  explicit CorrelatedErrors(const calx::linalg::Matrix& covariance, double symmetry_tolerance = 1e-12)
      : n_(covariance.n), l_(covariance.n * (covariance.n + 1) / 2) {
    if (covariance.a.size() != n_ * n_ || !(symmetry_tolerance >= 0 && std::isfinite(symmetry_tolerance)))
      throw std::invalid_argument("CorrelatedErrors: malformed matrix or invalid tolerance");
    for (std::size_t i = 0; i < n_; ++i)
      if (!(covariance(i, i) > 0 && std::isfinite(covariance(i, i))))
        throw std::domain_error("CorrelatedErrors: expected positive finite variances");
    for (std::size_t j = 0; j < n_; j++)
      for (std::size_t i = j; i < n_; i++) {
        const double a = covariance(i, j), b = covariance(j, i);
        const double tolerance = symmetry_tolerance * std::sqrt(covariance(i, i)) * std::sqrt(covariance(j, j));
        if (!(std::abs(a - b) <= tolerance))
          throw std::domain_error("CorrelatedErrors: asymmetric or nonfinite covariance");
        at(i, j) = a + (b - a) * .5;
      }
    // by rows, so that the inner products run along memory
    for (std::size_t i = 0; i < n_; i++) {
      double* ri = &l_[i * (i + 1) / 2];
      for (std::size_t j = 0; j <= i; j++) {
        const double* rj = &l_[j * (j + 1) / 2];
        double s = ri[j];
        for (std::size_t k = 0; k < j; k++) s -= ri[k] * rj[k];
        if (i == j) { if (!(s > 0 && std::isfinite(s))) throw std::domain_error("CorrelatedErrors: a covariance that is positive"); ri[i] = std::sqrt(s); }
        else ri[j] = s / rj[j];
      }
    }
  }
  std::size_t size() const { return n_; }
  // L⁻¹ r, whose square is χ²
  std::vector<double> whiten(std::vector<double> r) const {
    if (r.size() != n_) throw std::invalid_argument("CorrelatedErrors: one residual per observation");
    for (std::size_t i = 0; i < n_; i++) {
      const double* ri = &l_[i * (i + 1) / 2];
      double s = r[i];
      for (std::size_t k = 0; k < i; k++) s -= ri[k] * r[k];
      r[i] = s / ri[i];
    }
    return r;
  }
  double chi_squared(const std::vector<double>& r) const { double s = 0; for (const double v : whiten(r)) s += v * v; return s; }

 private:
  std::size_t n_ = 0;
  std::vector<double> l_;
  double& at(std::size_t i, std::size_t j) { return l_[i * (i + 1) / 2 + j]; }
};

// Distances to many redshifts of one universe, laid out once.
class Distances {
 public:
  explicit Distances(const Contents& c, double last = 2.6) : u_(universe(c)) {
    static const auto rule = calx::quadrature::gauss_legendre(6);
    const int n = 48;
    std::vector<double> x(n + 1), d(n + 1);
    const double top = std::log1p(last);
    for (int i = 1; i <= n; i++) {
      x[i] = top * i / n;
      d[i] = d[i - 1] + rule.on(x[i - 1], x[i], [&](double l) { return std::exp(l) / u_.expansion(std::exp(-l)); });
    }
    s_ = calx::approximation::Spline(x, d);
    hubble_ = u_.hubble_distance() / megaparsec;
  }
  double comoving(double z) const { return hubble_ * s_(std::log1p(z)); }                                        // Mpc
  double across(double z) const { return u_.transverse(comoving(z) * megaparsec) / megaparsec; }                 // D_M
  double along(double z) const { return hubble_ / u_.expansion(1 / (1 + z)); }                                   // D_H
  double mean(double z) const { const double m = across(z); return std::cbrt(z * m * m * along(z)); }            // D_V
  const physis::gravitation::Universe& space() const { return u_; }

 private:
  physis::gravitation::Universe u_;
  calx::approximation::Spline s_;
  double hubble_ = 0;
};

namespace detail {
inline std::ifstream open(const std::string& path) { std::ifstream f(path); if (!f) throw std::runtime_error("cosmology: cannot read " + path); return f; }
}

class Supernovae {
 public:
  // Pantheon+'s table and covariance; those beyond `nearest` and of the Hubble flow.
  static Supernovae pantheon_plus(const std::string& table, const std::string& covariance, double nearest = 0.01) {
    if (!(nearest >= 0 && std::isfinite(nearest))) throw std::invalid_argument("cosmology: invalid redshift cut");
    auto f = detail::open(table);
    std::string line, word;
    std::getline(f, line);
    std::vector<std::string> names;
    for (std::istringstream h(line); h >> word;) names.push_back(word);
    const auto column = [&](const char* n) { const auto i = std::find(names.begin(), names.end(), n); if (i == names.end()) throw std::runtime_error("cosmology: no column " + std::string(n)); return static_cast<std::size_t>(i - names.begin()); };
    const std::size_t zh = column("zHD"), ze = column("zHEL"), mb = column("m_b_corr");
    Supernovae s;
    std::vector<std::size_t> kept;
    std::size_t row = 0;
    for (; std::getline(f, line); row++) {
      std::istringstream r(line);
      std::vector<std::string> v;
      while (r >> word) v.push_back(word);
      if (v.size() != names.size()) throw std::runtime_error("cosmology: a row of another length in " + table);
      if (!(std::stod(v[zh]) > nearest)) continue;
      kept.push_back(row);
      s.z_.push_back(std::stod(v[zh])); s.seen_.push_back(std::stod(v[ze])); s.m_.push_back(std::stod(v[mb]));
    }
    auto g = detail::open(covariance);
    std::size_t n = 0;
    g >> n;
    if (!g || n != row || kept.empty()) throw std::runtime_error("cosmology: no selected supernovae or inconsistent table size");
    std::vector<double> all(n * n);
    for (double& v : all) if (!(g >> v)) throw std::runtime_error("cosmology: the covariance ends early");
    calx::linalg::Matrix c(kept.size());
    if (g >> word) throw std::runtime_error("cosmology: extra covariance entries");
    for (std::size_t i = 0; i < kept.size(); i++) for (std::size_t j = 0; j < kept.size(); j++) c(i, j) = all[kept[i] * n + kept[j]];
    // The published Pantheon+ triangles differ by up to 1.39e-6 in correlation units.
    s.errors_ = CorrelatedErrors(c, 2e-6);
    s.ones_ = s.errors_.whiten(std::vector<double>(kept.size(), 1.0));
    for (const double v : s.ones_) s.norm_ += v * v;
    return s;
  }
  std::size_t size() const { return z_.size(); }
  const std::vector<double>& redshift() const { return z_; }
  const std::vector<double>& heliocentric_redshift() const { return seen_; }
  const std::vector<double>& magnitude() const { return m_; }
  const CorrelatedErrors& errors() const { return errors_; }
  struct Fit { double chi_squared = 0, magnitude = 0; };  // of (1), and M for the universe's own H₀
  Fit fit(const Distances& d) const {
    std::vector<double> r(z_.size());
    for (std::size_t i = 0; i < r.size(); i++) r[i] = m_[i] - 5 * std::log10((1 + seen_[i]) * d.across(z_[i])) - 25;
    r = errors_.whiten(std::move(r));
    double a = 0, b = 0;
    for (std::size_t i = 0; i < r.size(); i++) { a += r[i] * r[i]; b += r[i] * ones_[i]; }
    return {a - b * b / norm_, b / norm_};
  }

 private:
  std::vector<double> z_, seen_, m_, ones_;
  CorrelatedErrors errors_;
  double norm_ = 0;
};

class Oscillations {
 public:
  static Oscillations read(const std::string& values, const std::string& covariance) {
    auto f = detail::open(values);
    Oscillations o;
    for (std::string line; std::getline(f, line);) {
      if (line.empty() || line[0] == '#') continue;
      std::istringstream r(line);
      Point p;
      std::string kind;
      if (!(r >> p.z >> p.value >> kind)) throw std::runtime_error("cosmology: a line that is not a distance in " + values);
      p.kind = kind == "DV_over_rs" ? Kind::mean : kind == "DM_over_rs" ? Kind::across : kind == "DH_over_rs" ? Kind::along : throw std::runtime_error("cosmology: no such distance, " + kind);
      o.points_.push_back(p);
    }
    auto g = detail::open(covariance);
    calx::linalg::Matrix c(o.points_.size());
    for (double& v : c.a) if (!(g >> v)) throw std::runtime_error("cosmology: the covariance ends early");
    std::string extra;
    if (o.points_.empty() || g >> extra) throw std::runtime_error("cosmology: empty BAO sample or extra covariance entries");
    o.errors_ = CorrelatedErrors(c);
    o.covariance_ = c;
    return o;
  }
  enum class Kind { mean, across, along };
  struct Point { double z = 0, value = 0; Kind kind = Kind::mean; };
  const std::vector<Point>& points() const { return points_; }
  const CorrelatedErrors& errors() const { return errors_; }
  const calx::linalg::Matrix& covariance() const { return covariance_; }
  double error(std::size_t i) const { return std::sqrt(covariance_(i, i)); }
  static double expected(const Point& p, const Distances& d, double ruler) { return (p.kind == Kind::mean ? d.mean(p.z) : p.kind == Kind::across ? d.across(p.z) : d.along(p.z)) / ruler; }
  double chi_squared(const Distances& d, double ruler) const {
    std::vector<double> r;
    for (const Point& p : points_) r.push_back(p.value - expected(p, d, ruler));
    return errors_.chi_squared(r);
  }

 private:
  std::vector<Point> points_;
  CorrelatedErrors errors_;
  calx::linalg::Matrix covariance_;
};

class Ruler {
 public:
  struct Marks { double last_scattering = 0, horizon = 0, drag_epoch = 0, ruler = 0; };  // z*, r*, z_d, r_d (Mpc)
  explicit Ruler(const Contents& c = planck_2018()) : b0_(std::log(c.baryons)), c0_(std::log(c.cold_matter)) {
    const double hb = 0.05, hc = 0.08;
    std::array<std::array<double, 4>, 9> f{};
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) {
      Contents d = c;
      d.baryons *= std::exp(hb * (i - 1)); d.cold_matter *= std::exp(hc * (j - 1));
      d.w0 = -1; d.wa = 0;
      const Recombination r(d);
      const double zs = r.last_scattering(), zd = r.drag_epoch();
      f[static_cast<std::size_t>(3 * i + j)] = {std::log(zs), std::log(r.sound_horizon(zs)), std::log(zd), std::log(r.sound_horizon(zd))};
    }
    for (std::size_t q = 0; q < 4; q++) {
      const auto g = [&](int i, int j) { return f[static_cast<std::size_t>(3 * (i + 1) + j + 1)][q]; };
      k_[q] = {g(0, 0), (g(1, 0) - g(-1, 0)) / (2 * hb), (g(0, 1) - g(0, -1)) / (2 * hc), (g(1, 0) - 2 * g(0, 0) + g(-1, 0)) / (2 * hb * hb),
               (g(0, 1) - 2 * g(0, 0) + g(0, -1)) / (2 * hc * hc), (g(1, 1) - g(1, -1) - g(-1, 1) + g(-1, -1)) / (4 * hb * hc)};
    }
  }
  Marks at(double baryons, double cold_matter) const {
    const double x = std::log(baryons) - b0_, y = std::log(cold_matter) - c0_;
    const auto v = [&](std::size_t q) { const auto& k = k_[q]; return std::exp(k[0] + k[1] * x + k[2] * y + k[3] * x * x + k[4] * y * y + k[5] * x * y); };
    return {v(0), v(1), v(2), v(3)};
  }

 private:
  double b0_, c0_;
  std::array<std::array<double, 6>, 4> k_{};
};

// (θ*, ω_b, ω_b + ω_c) of the microwave background.
class AcousticAngle {
 public:
  AcousticAngle() {
    calx::linalg::Matrix c(3);
    c.a = {0.006621e-9, 0.12444e-9, -1.1929e-9, 0.12444e-9, 21.344e-9, -94.001e-9, -1.1929e-9, -94.001e-9, 1488.4e-9};
    errors_ = CorrelatedErrors(c);
  }
  static double angle(const Distances& near, const Ruler::Marks& m) { return m.horizon / (near.space().transverse_distance(m.last_scattering) / megaparsec); }
  double chi_squared(const Distances& d, const Contents& c, const Ruler::Marks& m) const { return errors_.chi_squared({angle(d, m) - 0.01041, c.baryons - 0.02223, c.baryons + c.cold_matter - 0.14208}); }

 private:
  CorrelatedErrors errors_;
};

// Planck's spectra in bins of ℓ: D_ℓ in μK² and its error.
struct BinnedSpectrum {
  std::vector<double> l, d, error, best;
  static BinnedSpectrum read(const std::string& path) {
    auto f = detail::open(path);
    BinnedSpectrum b;
    for (std::string line; std::getline(f, line);) {
      if (line.empty() || line[0] == '#') continue;
      std::istringstream r(line);
      double l, d, down, up, best;
      if (!(r >> l >> d >> down >> up >> best)) throw std::runtime_error("cosmology: a line that is not a bin in " + path);
      b.l.push_back(l); b.d.push_back(d); b.error.push_back(0.5 * (down + up)); b.best.push_back(best);
    }
    return b;
  }
  // a spectrum D_ℓ given at every ℓ from 0, as bin i sees it: the mean over the thirty multipoles from 30(i + 1), each by its 2ℓ + 1 waves
  // (the likelihood's own weights are not published with the bins; below ℓ = 150 they matter)
  double seen(const std::vector<double>& spectrum, std::size_t i) const {
    double sum = 0, all = 0;
    for (std::size_t j = 30 * (i + 1); j < 30 * (i + 2) && j < spectrum.size(); j++) { const double w = 2 * static_cast<double>(j) + 1; sum += w * spectrum[j]; all += w; }
    return sum / all;
  }
  // its χ², each bin's error taken as its own
  double chi_squared(const std::vector<double>& spectrum) const {
    double s = 0;
    for (std::size_t i = 0; i < l.size(); i++) { const double r = (d[i] - seen(spectrum, i)) / error[i]; s += r * r; }
    return s;
  }
};

}  // namespace astronomy::cosmology
