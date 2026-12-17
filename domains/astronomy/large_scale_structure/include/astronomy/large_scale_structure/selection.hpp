// Angular selection on a sparse NESTED HEALPix grid (Górski et al. 2005).
// Sampling uses the equal-area projection itself, not pixel centres.

#pragma once

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <stdexcept>
#include <utility>
#include <vector>

#include <astronomy/large_scale_structure/pairs.hpp>
#include <calx/random/stream.hpp>

namespace astronomy::large_scale_structure {

struct MaskPixel {
  std::uint64_t index;
  double completeness = 1;
};

struct SkyPosition { double ra, dec; };  // radians

class SurveyMask {
 public:
  SurveyMask(unsigned nside, std::vector<MaskPixel> pixels) : n_(nside), pixels_(std::move(pixels)) {
    if (!std::has_single_bit(nside) || nside > (1u << 24) || pixels_.empty())
      throw std::invalid_argument("expected a nonempty mask and power-of-two NSIDE up to 2^24");
    std::sort(pixels_.begin(), pixels_.end(), [](const auto& a, const auto& b) { return a.index < b.index; });
    double sum = 0;
    for (std::size_t i = 0; i < pixels_.size(); ++i) {
      const auto [id, probability] = pixels_[i];
      if (id >= 12 * n_ * n_ || (i && pixels_[i - 1].index == id) || !(probability >= 0 && probability <= 1))
        throw std::invalid_argument("invalid or repeated mask pixel");
      cdf_.push_back(sum += probability);
    }
    if (!(sum > 0)) throw std::invalid_argument("empty effective sky area");
  }

  double solid_angle() const { return 4 * std::numbers::pi * cdf_.back() / (12 * n_ * n_); }

  std::uint64_t pixel(SkyPosition sky) const {
    if (!(std::isfinite(sky.ra) && std::abs(sky.dec) <= std::numbers::pi / 2))
      throw std::invalid_argument("expected finite angles in radians");
    double phi = std::fmod(sky.ra, 2 * std::numbers::pi);
    if (phi < 0) phi += 2 * std::numbers::pi;
    const double z = std::sin(sky.dec), t = phi / (std::numbers::pi / 2);
    std::uint64_t face, x, y;
    if (std::abs(z) <= 2. / 3) {
      // The descending and ascending edges of equatorial diamonds have
      // constant t − 3z/4 and t + 3z/4. Their face indices locate the band.
      const auto down = static_cast<std::uint64_t>(n_ * (t + .5 - .75 * z));
      const auto up = static_cast<std::uint64_t>(n_ * (t + .5 + .75 * z));
      const auto d = down / n_, u = up / n_;
      face = d < u ? d % 4 : d > u ? 8 + u % 4 : 4 + u % 4;
      x = up % n_;
      y = n_ - 1 - down % n_;
    } else {
      const auto quadrant = std::min<std::uint64_t>(3, static_cast<std::uint64_t>(t));
      // cos(dec)/sqrt(1+|z|) avoids loss of precision close to either pole.
      const double r = n_ * std::cos(sky.dec) * std::sqrt(3 / (1 + std::abs(z)));
      const auto a = std::min(n_ - 1, static_cast<std::uint64_t>((t - quadrant) * r));
      const auto b = std::min(n_ - 1, static_cast<std::uint64_t>((1 + quadrant - t) * r));
      face = quadrant + (z > 0 ? 0 : 8);
      x = z > 0 ? n_ - 1 - b : a;
      y = z > 0 ? n_ - 1 - a : b;
    }
    std::uint64_t id = face * n_ * n_;
    for (std::uint64_t bit = 1; bit < n_; bit *= 2)
      id += bit * ((x & bit) + 2 * (y & bit));
    return id;
  }

  double completeness(SkyPosition sky) const {
    const auto id = pixel(sky);
    const auto p = std::lower_bound(pixels_.begin(), pixels_.end(), id,
                                    [](const MaskPixel& p, std::uint64_t x) { return p.index < x; });
    return p == pixels_.end() || p->index != id ? 0 : p->completeness;
  }

  SkyPosition draw(calx::random::Stream& rng) const {
    const double u = std::min(rng.uniform() * cdf_.back(), std::nextafter(cdf_.back(), 0.));
    const auto i = std::upper_bound(cdf_.begin(), cdf_.end(), u) - cdf_.begin();
    const auto id = pixels_[i].index, face = id / (n_ * n_);
    std::uint64_t x = 0, y = 0;
    for (std::uint64_t bit = 1; bit < n_; bit *= 2) {
      if (id & (bit * bit)) x += bit;
      if (id & (2 * bit * bit)) y += bit;
    }
    const double a = (x + rng.uniform()) / n_, b = (y + rng.uniform()) / n_;
    const double ring = 2 + face / 4 - a - b, radius = std::min({ring, 1., 4 - ring});
    const double meridian = 2 * (face % 4) + (face / 4 == 1 ? 0 : 1);
    const double ra = (meridian + (a - b) / radius) * (std::numbers::pi / 4);
    const double dec = ring < 1 ? std::numbers::pi / 2 - 2 * std::asin(radius / std::sqrt(6.))
                     : ring > 3 ? 2 * std::asin(radius / std::sqrt(6.)) - std::numbers::pi / 2
                     : std::asin((2 - ring) * 2 / 3);
    return {ra < 0 ? ra + 2 * std::numbers::pi : ra, dec};
  }

 private:
  std::uint64_t n_;
  std::vector<MaskPixel> pixels_;
  std::vector<double> cdf_;
};

// One separable radial selection per mask. Combine disjoint masks with
// different dN/dz for different depths. Heights are counts per unit redshift.
inline std::vector<Tracer> random_catalogue(const SurveyMask& mask, const cosmology::Distances& distances,
                                            std::span<const double> edges, std::span<const double> heights,
                                            std::size_t count, calx::random::Stream& rng) {
  if (heights.empty() || edges.size() != heights.size() + 1 || !(edges.front() >= 0))
    throw std::invalid_argument("expected one radial density per interval");
  std::vector<double> cumulative;
  double total = 0;
  for (std::size_t i = 0; i < heights.size(); ++i) {
    const double width = edges[i + 1] - edges[i];
    if (!(width > 0 && heights[i] >= 0)) throw std::invalid_argument("invalid radial distribution");
    cumulative.push_back(total += width * heights[i]);
  }
  if (!(total > 0 && std::isfinite(total))) throw std::invalid_argument("invalid radial normalization");
  std::vector<Tracer> output;
  output.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    const auto sky = mask.draw(rng);
    const double u = std::min(rng.uniform() * total, std::nextafter(total, 0.));
    const auto j = std::upper_bound(cumulative.begin(), cumulative.end(), u) - cumulative.begin();
    const double z = std::lerp(edges[j], edges[j + 1], rng.uniform());
    output.push_back(from_sky(distances, sky.ra, sky.dec, z));
  }
  return output;
}

}  // namespace astronomy::large_scale_structure
