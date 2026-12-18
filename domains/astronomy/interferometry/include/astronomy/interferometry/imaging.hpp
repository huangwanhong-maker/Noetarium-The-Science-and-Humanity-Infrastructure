// Direct Fourier synthesis of calibrated snapshots. On-grid Högbom CLEAN
// recomputes the residual map, so nonzero w does not require a shift-invariant PSF.
#pragma once
#include <astronomy/interferometry/visibility.hpp>
#include <limits>

namespace astronomy::interferometry {
struct Grid {
  std::size_t side; // odd, with the phase centre at (side/2, side/2)
  double pitch;     // separation in direction cosines
  std::size_t size() const {
    if (!side || side % 2 != 1 || side > std::numeric_limits<std::size_t>::max() / side ||
        !(pitch > 0 && std::isfinite(pitch)) || double(side / 2) * pitch >= std::sqrt(.5))
      throw std::invalid_argument("invalid image grid");
    return side * side;
  }
  Direction direction(std::size_t i) const {
    if (i >= size()) throw std::out_of_range("image pixel");
    return {(double(i % side) - double(side / 2)) * pitch, (double(i / side) - double(side / 2)) * pitch};
  }
};
struct CleanSettings {
  double gain = .15;    // fraction of signed peak subtracted
  double threshold = 0; // Jy per dirty beam
  std::size_t limit = 1000;
  bool positive = false;
};
struct Deconvolution {
  std::vector<double> components;    // summed on-grid point fluxes in Jy
  std::vector<double> residual;      // Jy per dirty beam
  std::vector<Complex> visibilities; // residual in measurement order
  std::size_t iterations = 0;
  bool converged = false;
};

// Suitable for small validation images. O(n_visibility * n_pixel) storage.
class Synthesis {
public:
  Synthesis(Grid grid, std::span<const Datum> data) : grid_(grid) {
    const auto n = grid.size();
    if (data.empty() || data.size() > kernel_.max_size() / n) throw std::invalid_argument("invalid synthesis size");
    double sum = 0;
    for (const auto& d : data) {
      d.validate();
      double w = 1 / d.sigma / d.sigma;
      if (!(w > 0 && std::isfinite(w))) throw std::invalid_argument("invalid inverse noise power");
      weight_.push_back(w);
      sum += w;
      observed_.push_back(d.visibility);
    }
    if (!std::isfinite(sum)) throw std::overflow_error("natural weights overflow");
    noise_ = 1 / std::sqrt(sum);
    for (double& w : weight_)
      w /= sum;
    kernel_.reserve(n * data.size());
    for (std::size_t i = 0; i < n; ++i) {
      const auto d = grid.direction(i);
      for (const auto& row : data)
        kernel_.push_back(fringe(row.baseline, d));
    }
  }
  double thermal_noise() const { return noise_; }
  std::vector<double> dirty() const { return image(observed_); }
  std::vector<double> beam() const { return image(std::vector<Complex>(observed_.size(), 1.)); }
  std::vector<double> image(std::span<const Complex> data) const {
    if (data.size() != observed_.size()) throw std::invalid_argument("visibility dimensions");
    std::vector<double> pixels(grid_.size());
    for (std::size_t i = 0; i < pixels.size(); ++i) {
      double flux = 0;
      for (std::size_t j = 0; j < data.size(); ++j)
        flux += weight_[j] * std::real(data[j] * std::conj(kernel_[i * data.size() + j]));
      if (!std::isfinite(flux)) throw std::runtime_error("invalid synthesized intensity");
      pixels[i] = flux;
    }
    return pixels;
  }
  Deconvolution clean(CleanSettings settings = {}, std::span<const unsigned char> mask = {}) const {
    if (!(settings.gain > 0 && settings.gain <= 1 && settings.threshold >= 0 && std::isfinite(settings.threshold)))
      throw std::invalid_argument("invalid CLEAN controls");
    const auto n = grid_.size();
    if (!mask.empty() && (mask.size() != n || std::ranges::none_of(mask, [](auto v) { return v != 0; })))
      throw std::invalid_argument("invalid CLEAN window");
    Deconvolution out{std::vector<double>(n), {}, observed_};
    for (;;) {
      out.residual = image(out.visibilities);
      std::size_t k = 0;
      double peak = 0;
      for (std::size_t i = 0; i < n; ++i) {
        if (!mask.empty() && !mask[i]) continue;
        const double score = settings.positive ? out.residual[i] : std::abs(out.residual[i]);
        if (score > peak) {
          peak = score;
          k = i;
        }
      }
      if (peak <= settings.threshold) {
        out.converged = true;
        break;
      }
      if (out.iterations == settings.limit) break;
      const double flux = settings.gain * out.residual[k];
      out.components[k] += flux;
      for (std::size_t j = 0; j < out.visibilities.size(); ++j)
        out.visibilities[j] -= flux * kernel_[k * out.visibilities.size() + j];
      ++out.iterations;
    }
    return out;
  }
  // Gaussian restored model only, in Jy per unit-peak clean beam. Retain
  // the residual separately since its beam area is generally different.
  std::vector<double> restore(std::span<const double> components, double fwhm) const {
    if (!(fwhm > 0 && std::isfinite(fwhm)) || components.size() != grid_.size())
      throw std::invalid_argument("invalid beam or model");
    std::vector<double> pixels(components.size());
    for (std::size_t i = 0; i < components.size(); ++i) {
      if (components[i] == 0) continue;
      if (!std::isfinite(components[i])) throw std::invalid_argument("invalid component");
      const auto p = grid_.direction(i);
      for (std::size_t j = 0; j < components.size(); ++j) {
        const auto q = grid_.direction(j);
        const double r = std::hypot(p.l - q.l, p.m - q.m) / fwhm;
        pixels[j] += components[i] * std::exp(-4 * std::numbers::ln2 * r * r);
      }
    }
    return pixels;
  }

private:
  Grid grid_;
  std::vector<double> weight_;
  std::vector<Complex> observed_, kernel_;
  double noise_;
};
} // namespace astronomy::interferometry
