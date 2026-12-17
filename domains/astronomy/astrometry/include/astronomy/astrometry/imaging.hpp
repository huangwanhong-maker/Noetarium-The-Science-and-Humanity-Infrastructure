// CCD reduction and point-source fitting. See imaging.md for the noise model.
// Pixel centres have integer coordinates. Rows increase with y.
#pragma once

#include <astronomy/astrometry/plate.hpp>
#include <calx/solvers/systems.hpp>

#include <algorithm>
#include <cstdint>
#include <optional>

namespace astronomy::astrometry {

struct Camera {
  double gain;          // electrons per ADU
  double read_noise;    // electrons RMS, positive Gaussian noise floor
  double exposure;      // seconds
  double saturation;    // raw ADU
};

struct Correction {
  double bias = 0;       // ADU
  double dark = 0;       // electrons per second, bias removed
  double flat = 1;       // relative sensitivity, normalized around 1
  double bias_var = 0, dark_var = 0, flat_var = 0;  // in the respective units squared
  bool masked = false;
};

struct Sample {
  double signal = 0;      // corrected electrons
  double variance = 0;    // estimated from observation
  double additive = 0, shot = 0, fractional = 0;  // variance as a function of model signal
  bool valid() const { return variance > 0 && std::isfinite(variance) && std::isfinite(signal); }
  double noise_squared(double model) const {
    return additive + shot * std::max(0., model) + fractional * model * model;
  }
};

class Exposure {
 public:
  Exposure(std::size_t width, std::size_t height, std::span<const double> raw, Camera camera,
           std::span<const Correction> calibration = {}) : width_(width), height_(height) {
    const auto [gain, rn, dt, sat] = camera;
    if (!width || !height || width > std::numeric_limits<int>::max() || height > std::numeric_limits<int>::max() ||
        raw.size() / width != height || raw.size() % width || (!calibration.empty() && calibration.size() != raw.size()) ||
        !(gain > 0 && dt > 0 && rn > 0 && sat > 0 && std::isfinite(gain+dt+rn+sat)))
      throw std::invalid_argument("CCD: invalid dimensions, calibration or detector");
    pixels_.resize(raw.size());
    for (std::size_t i = 0; i < raw.size(); ++i) {
      const auto c = calibration.empty() ? Correction{} : calibration[i];
      if (c.masked || !(c.flat > 0 && std::isfinite(c.flat)) || !(raw[i] < sat && std::isfinite(raw[i]))) continue;
      if (!(c.dark >= 0 && c.dark_var >= 0 && c.bias_var >= 0 && c.flat_var >= 0 &&
            std::isfinite(c.bias+c.dark+c.dark_var+c.bias_var+c.flat_var)))
        throw std::invalid_argument("CCD: invalid calibration entry");
      Sample& p = pixels_[i];
      p.signal = (gain * (raw[i] - c.bias) - dt * c.dark) / c.flat;
      p.additive = (rn*rn + dt*c.dark + gain*gain*c.bias_var + dt*dt*c.dark_var) / (c.flat*c.flat);
      p.shot = 1 / c.flat;
      p.fractional = c.flat_var / (c.flat*c.flat);
      p.variance = p.noise_squared(p.signal);
    }
  }
  int width() const { return width_; }
  int height() const { return height_; }
  const Sample& at(int x, int y) const {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) throw std::out_of_range("CCD: pixel outside exposure");
    return pixels_[std::size_t(y)*width_+x];
  }
 private:
  int width_, height_;
  std::vector<Sample> pixels_;
};

struct Detection {
  Pixel centre;
  double electrons, sky, sky_dx, sky_dy; // background and gradients at the integer seed
  calx::linalg::Matrix covariance;       // x, y, flux, sky, sky_dx, sky_dy
  double chi_squared;
  std::size_t dof;
  double snr() const { return electrons / std::sqrt(covariance(2, 2)); }
};

struct Seeing {
  double sigma;                // Gaussian standard deviation in pixels
  double threshold = 6;        // fitted flux / standard error
  double max_reduced_chi2 = 3;
  int radius = 5;              // half-width of the square fit stamp
};

namespace imaging_detail {
inline void validate(Seeing s) {
  if (!(s.radius >= 2 && s.radius <= 1024 && s.sigma > 0 && s.threshold > 0 && s.max_reduced_chi2 > 0 &&
        std::isfinite(s.sigma+s.threshold+s.max_reduced_chi2)))
    throw std::invalid_argument("CCD: invalid source model");
}
// Integrate over a pixel and differentiate with respect to the source position.
inline std::pair<double, double> profile(double dx, double sigma) {
  const double a = (dx-0.5)/sigma, b = (dx+0.5)/sigma;
  return {0.5*(std::erf(b/std::numbers::sqrt2)-std::erf(a/std::numbers::sqrt2)),
          (std::exp(-0.5*a*a)-std::exp(-0.5*b*b))/(sigma*std::sqrt(2*std::numbers::pi))};
}
struct Point { int x, y; Sample p; double scale; };
}  // namespace imaging_detail

// Fit a constant-width point-spread function and a tilted sky. The seed can
// come from blind detection or a plate solution from a different exposure.
inline std::optional<Detection> fit_source(const Exposure& image, int x, int y, Seeing psf) {
  using namespace imaging_detail;
  validate(psf);
  const int r = psf.radius;
  if (x < r || x >= image.width()-r || y < r || y >= image.height()-r) return {};
  std::vector<Point> stamp;
  std::vector<double> rim;
  double peak = -std::numeric_limits<double>::infinity();
  for (int j = -r; j <= r; ++j) for (int i = -r; i <= r; ++i) {
    const auto p = image.at(x+i, y+j);
    if (!p.valid()) continue;
    stamp.push_back({i,j,p,1});
    if (std::max(std::abs(i),std::abs(j)) == r) rim.push_back(p.signal);
    if (std::abs(i) <= 1 && std::abs(j) <= 1) peak = std::max(peak, p.signal);
  }
  if (rim.size() < 4 || stamp.size() < 12) return {};
  std::nth_element(rim.begin(), rim.begin()+rim.size()/2, rim.end());
  const double sky = rim[rim.size()/2];
  if (!(peak > sky)) return {};
  using Params = std::vector<double>;
  const auto terms = [&](const Point& v, const Params& a) {
    const auto [px, gx] = profile(v.x-a[0],psf.sigma);
    const auto [py, gy] = profile(v.y-a[1],psf.sigma);
    return std::array<double,6>{a[2]*gx*py,a[2]*px*gy,px*py,1.,double(v.x),double(v.y)};
  };
  const auto signal = [&](const Point& v, const Params& a) {
    return a[2]*terms(v,a)[2]+a[3]+a[4]*v.x+a[5]*v.y;
  };
  auto residual = [&](const Params& a) {
    Params e;
    e.reserve(stamp.size());
    for (const auto& v : stamp) e.push_back((signal(v,a)-v.p.signal)*v.scale);
    return e;
  };
  auto jacobian = [&](const Params& a) {
    calx::linalg::Rectangular J(stamp.size(),6);
    for (std::size_t i = 0; i < stamp.size(); ++i) {
      const auto t = terms(stamp[i],a);
      for (std::size_t j = 0; j < t.size(); ++j) J(i,j) = t[j]*stamp[i].scale;
    }
    return J;
  };
  Params a{0,0,(peak-sky)/std::pow(profile(0,psf.sigma).first,2),sky,0,0};
  calx::solvers::LeastSquaresSolution best;
  // Iteratively recompute Poisson weights from the model, avoiding a downward
  // bias from giving negative fluctuations systematically larger weights.
  for (int iteration = 0; iteration < 4; ++iteration) {
    double change = 0;
    for (auto& v : stamp) {
      const double variance = v.p.noise_squared(signal(v,a));
      if (!(variance > 0 && std::isfinite(variance))) return {};
      const double weight = 1/std::sqrt(variance);
      change = std::max(change, std::abs(weight/v.scale-1));
      v.scale = weight;
    }
    if (iteration && change < 1e-6) break;
    best = calx::solvers::levenberg_marquardt(residual,jacobian,a,{1e-8,1e-11,1e-11,1e-3,32});
    a = best.x;
    if (!best.converged || !(a[2] > 0 && std::hypot(a[0],a[1]) < 1.8 && std::isfinite(best.cost))) return {};
  }
  try {
    auto covariance = detail::solve(std::move(best.jacobian),best.residual).covariance;
    return Detection{{x+a[0],y+a[1]},a[2],a[3],a[4],a[5],std::move(covariance),2*best.cost,stamp.size()-6};
  } catch (const std::domain_error&) { return {}; }
}

// Candidate statistic is the flux significance of a pixel-integrated Gaussian
// after projecting out a constant sky. The final fit uses the full noise law.
inline std::vector<Detection> find_sources(const Exposure& image, Seeing psf) {
  using namespace imaging_detail;
  validate(psf);
  const int r = psf.radius;
  if (image.width() <= 2*r || image.height() <= 2*r) return {};
  std::vector<double> kernel;
  for (int i = -r; i <= r; ++i) kernel.push_back(profile(i,psf.sigma).first);
  const int w = image.width(), h = image.height();
  std::vector<double> score(std::size_t(w)*h);
  for (int y = r; y < h-r; ++y) for (int x = r; x < w-r; ++x) {
    double n = 0, p = 0, pp = 0, f = 0, pf = 0, var = 0, kv = 0, kkv = 0;
    for (int j = -r; j <= r; ++j) for (int i = -r; i <= r; ++i) {
      const auto& v = image.at(x+i,y+j);
      if (!v.valid()) continue;
      const double k = kernel[i+r]*kernel[j+r];
      n += 1;
      p += k;
      pp += k*k;
      f += v.signal;
      pf += k*v.signal;
      var += v.variance;
      kv += k*v.variance;
      kkv += k*k*v.variance;
    }
    if (n >= 12 && pp*n > p*p) {
      const double mean = p/n, noise = kkv-2*mean*kv+mean*mean*var;
      if (noise>0) score[std::size_t(y)*w+x] = (pf-mean*f)/std::sqrt(noise);
    }
  }
  std::vector<Detection> result;
  for (int y = r; y < h-r; ++y) for (int x = r; x < w-r; ++x) {
    const auto k = std::size_t(y)*w+x;
    if (score[k] < psf.threshold*0.65) continue;
    bool peak = true;
    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
      const auto l = std::size_t(y+j)*w+(x+i);
      if (score[l] > score[k] || (score[l] == score[k] && l < k)) peak = false;
    }
    if (!peak) continue;
    auto src = fit_source(image,x,y,psf);
    if (src && src->snr() >= psf.threshold && src->chi_squared <= psf.max_reduced_chi2*src->dof)
      result.push_back(std::move(*src));
  }
  std::sort(result.begin(), result.end(), [](const auto& a,const auto& b){ return a.electrons > b.electrons; });
  return result;
}
}  // namespace astronomy::astrometry
